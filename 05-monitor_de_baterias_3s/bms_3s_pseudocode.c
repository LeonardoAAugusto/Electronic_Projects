/*
 * Projeto: Monitor de Baterias 3S do EPS (PocketQube)
 * Arquivo: bms_3s_pseudocode.c
 * Descricao: Pseudocodigo de referencia para aquisicao de celulas via
 *            BQ7692006 (I2C mestre local) e exposicao de telemetria para
 *            o OBDH (I2C escravo a 100 kHz).
 * Nota: Funcoes de HAL/RTOS e calculo de crc8() estao abstraidos.
 */

/* ===== Constantes ===== */
#define EPS_ADDR      0x30u  /* escravo no barramento do OBDH (I2C_A, 100 kHz) */
#define AFE_ADDR      0x18u  /* BQ7692006 no barramento local (I2C_B, mestre)  */
#define REG_SYS_STAT  0x00u
#define REG_SYS_CTRL1 0x04u
#define REG_CC_CFG    0x0Bu
#define REG_VC1_HI    0x0Cu  /* celula 1 = VC1-VC0                              */
#define REG_VC2_HI    0x0Eu  /* celula 2 = VC2-VC1                              */
#define REG_VC5_HI    0x14u  /* celula 3 = VC5-VC4 (VC3 e VC4 em curto no 3S)   */
#define REG_ADCGAIN1  0x50u
#define REG_ADCOFFSET 0x51u
#define REG_ADCGAIN2  0x59u
#define V_MIN_MV      2000u  /* faixa de plausibilidade da medida */
#define V_MAX_MV      4500u
#define MAX_RETRY     3
#define FAIL_LIMIT    3
#define ST_AFE_OK     0x01u
#define ST_STALE      0x02u
#define ST_RANGE      0x04u
#define ST_AFE_RST    0x08u
enum { OK = 0, ERR_COMM = 1, ERR_RANGE = 2 };

/* ===== Variaveis ===== */
static volatile uint8_t frame_active[12];  /* lido pela ISR do I2C_A */
static uint8_t  frame_shadow[12], tx_snap[12];
static volatile uint8_t reg_ptr;
static volatile bool tick_500ms;
static uint16_t adc_gain_uv;
static int16_t  adc_offset_mv;
static uint8_t  seq, fail_cnt;

/* ===== Programa principal ===== */
int main(void)
{
    clock_init(); gpio_init(); wdt_init(4000 /*ms*/);
    i2c_a_slave_init(EPS_ADDR, 100000);                /* para o OBDH */
    i2c_b_master_init(100000);                         /* para o AFE  */
    if (!afe_boot_and_config()) fail_cnt = FAIL_LIMIT; /* forca recuperacao */
    rtc_periodic_init(500 /*ms*/);                     /* acorda o MCU a cada 500 ms */
    for (;;) {
        mcu_sleep_until_irq();                         /* modo STOP, baixo consumo */
        if (tick_500ms) {
            tick_500ms = false;
            measure_and_publish();
            wdt_kick();
        }
    }
}

/* ===== AFE: boot e configuracao ===== */
static bool afe_boot_and_config(void)
{
    uint8_t g1, g2, off;
    gpio_write(BOOT_PIN, 1); delay_ms(50); gpio_write(BOOT_PIN, 0); /* borda de subida em TS1 */
    delay_ms(300);                                                   /* >= 250 ms antes da 1a leitura */
    if (!i2c_b_write(AFE_ADDR, REG_CC_CFG, 0x19)) return false;      /* valor exigido */
    if (!i2c_b_write(AFE_ADDR, REG_SYS_CTRL1, 0x10)) return false;   /* ADC_EN = 1    */
    if (!i2c_b_read(AFE_ADDR, REG_ADCGAIN1, &g1, 1) ||
        !i2c_b_read(AFE_ADDR, REG_ADCGAIN2, &g2, 1) ||
        !i2c_b_read(AFE_ADDR, REG_ADCOFFSET, &off, 1)) return false;
    adc_gain_uv   = 365u + (((g1 & 0x0Cu) << 1) | ((g2 & 0xE0u) >> 5)); /* uV/LSB */
    adc_offset_mv = (int8_t)off;                                         /* mV     */
    return true;
}

static void afe_recover(void)
{
    i2c_b_reset();                    /* libera o barramento (clock pulses/re-init) */
    afe_boot_and_config();
}

/* ===== Leitura de uma celula (14 bits, HI+LO em uma transacao atomica) ===== */
static int afe_read_cell_mv(uint8_t reg_hi, uint16_t *mv)
{
    uint8_t b[2];
    if (!i2c_b_read(AFE_ADDR, reg_hi, b, 2)) return ERR_COMM;
    uint16_t raw = ((uint16_t)(b[0] & 0x3Fu) << 8) | b[1];
    int32_t v = ((int32_t)adc_gain_uv * raw) / 1000 + adc_offset_mv;
    if (v < V_MIN_MV || v > V_MAX_MV) return ERR_RANGE;
    *mv = (uint16_t)v;
    return OK;
}

/* ===== Ciclo de medicao e publicacao ===== */
static void measure_and_publish(void)
{
    static const uint8_t reg[3] = { REG_VC1_HI, REG_VC2_HI, REG_VC5_HI };
    uint16_t mv[3];
    uint8_t status = 0, n_ok = 0, sys;

    for (int i = 0; i < 3; i++) {
        int r = ERR_COMM;
        for (int t = 0; t < MAX_RETRY && r == ERR_COMM; t++)
            r = afe_read_cell_mv(reg[i], &mv[i]);
        if (r == OK) n_ok++;
        else { mv[i] = 0xFFFFu; status |= (r == ERR_COMM) ? ST_STALE : ST_RANGE; }
    }
    if (i2c_b_read(AFE_ADDR, REG_SYS_STAT, &sys, 1) && (sys & 0x20u)) { /* DEVICE_XREADY */
        i2c_b_write(AFE_ADDR, REG_SYS_STAT, 0x20u);                      /* limpa o flag  */
        status |= ST_AFE_RST;
    }
    if (n_ok == 0) { if (++fail_cnt >= FAIL_LIMIT) { afe_recover(); fail_cnt = 0; } }
    else           { fail_cnt = 0; status |= ST_AFE_OK; }

    uint16_t pack = (n_ok == 3) ? (uint16_t)(mv[0] + mv[1] + mv[2]) : 0xFFFFu;
    frame_shadow[0] = FW_ID;  frame_shadow[1] = status;
    for (int i = 0; i < 3; i++) {
        frame_shadow[2 + 2*i] = mv[i] >> 8;
        frame_shadow[3 + 2*i] = mv[i] & 0xFF;
    }
    frame_shadow[8] = pack >> 8; frame_shadow[9] = pack & 0xFF;
    frame_shadow[10] = ++seq;
    frame_shadow[11] = crc8(frame_shadow, 11, 0x07);

    irq_disable(); memcpy((void *)frame_active, frame_shadow, 12); irq_enable(); /* troca atomica */
}

/* ===== Escravo I2C (ISRs do I2C_A, atendendo o OBDH) ===== */
void i2c_a_addr_match_isr(bool is_read)   /* inicio de transacao */
{
    if (is_read) memcpy(tx_snap, (const void *)frame_active, 12); /* quadro coerente */
}
void i2c_a_rx_byte_isr(uint8_t b)  { reg_ptr = b; }              /* ponteiro de registrador */
uint8_t i2c_a_tx_byte_isr(void)
{
    if (reg_ptr >= 12) return 0xFF;
    return tx_snap[reg_ptr++];
}
void rtc_wakeup_isr(void) { tick_500ms = true; }
void i2c_a_timeout_isr(void) { i2c_a_release_bus(); }  /* clock stretching > 25 ms */
