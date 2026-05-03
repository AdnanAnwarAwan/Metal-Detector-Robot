/**
 * @file    gsm_sim7600.c
 * @brief   SIM7600 4G LTE module — AT command interface
 *
 * Industrial upgrade from SIM800L:
 *   SIM800L: 2G GPRS only, 85.6kbps data, no 4G
 *   SIM7600: 4G LTE Cat-4, 150Mbps downlink, SMS + voice + HTTP
 *
 * Used for:
 *   - Receiving voice calls (DTMF control tones decoded by MT8870)
 *   - Sending SMS detection alerts with GPS coordinates
 *   - HTTP POST to Firebase Realtime Database (telemetry + detections)
 *
 * @author  Adnan Anwar Awan
 */

#include "gsm_sim7600.h"
#include "main.h"
#include <string.h>
#include <stdio.h>

extern UART_HandleTypeDef huart2;

/* ── Configuration — update before deployment ─────────────────────────── */
#define OPERATOR_NUMBER   "+1XXXXXXXXXX"
#define FIREBASE_HOST     "your-project-id.firebaseio.com"
#define FIREBASE_AUTH     "your-database-secret-key"
#define APN               "your-carrier-apn"

/* ── Helper: send AT command, wait ms, optional response check ─────────── */
static void AT(const char *cmd, uint32_t wait_ms) {
    HAL_UART_Transmit(&huart2, (uint8_t*)cmd, strlen(cmd), 200);
    HAL_UART_Transmit(&huart2, (uint8_t*)"\r\n", 2, 10);
    HAL_Delay(wait_ms);
}

/* ─────────────────────────────────────────────────────────────────────────
 * Initialise SIM7600
 * ───────────────────────────────────────────────────────────────────────── */
void GSM_Init(void) {
    HAL_Delay(5000);                       /* SIM7600 power-on boot time */
    AT("AT",                    500);      /* Check alive */
    AT("ATE0",                  200);      /* Disable echo */
    AT("AT+CMGF=1",             200);      /* SMS text mode */
    AT("AT+CNMI=1,2,0,0,0",    200);      /* New SMS to UART */
    AT("AT+CLIP=1",             200);      /* Show caller ID on incoming */

    /* Configure 4G data for Firebase */
    char apn_cmd[80];
    snprintf(apn_cmd, sizeof(apn_cmd),
             "AT+CGDCONT=1,\"IP\",\"%s\"", APN);
    AT(apn_cmd,  500);
    AT("AT+CGACT=1,1", 3000);             /* Activate PDP context */

    printf("SIM7600: initialised\r\n");
}

/* ─────────────────────────────────────────────────────────────────────────
 * Send SMS alert
 * ───────────────────────────────────────────────────────────────────────── */
void GSM_SendSMS(const char *message) {
    char cmd[64];
    snprintf(cmd, sizeof(cmd), "AT+CMGS=\"%s\"", OPERATOR_NUMBER);
    AT(cmd, 500);
    /* Send message body */
    HAL_UART_Transmit(&huart2, (uint8_t*)message, strlen(message), 1000);
    /* Ctrl+Z terminates the SMS */
    uint8_t ctrlz = 0x1A;
    HAL_UART_Transmit(&huart2, &ctrlz, 1, 100);
    HAL_Delay(4000);  /* Wait for send confirmation */
    printf("SMS sent\r\n");
}

/* ─────────────────────────────────────────────────────────────────────────
 * HTTP POST to Firebase Realtime Database
 * ───────────────────────────────────────────────────────────────────────── */
void GSM_PostFirebase(const char *path, const char *json_body) {
    AT("AT+HTTPINIT", 500);

    /* Build Firebase URL with auth token */
    char url[256];
    snprintf(url, sizeof(url),
             "AT+HTTPPARA=\"URL\","
             "\"https://%s%s.json?auth=%s\"",
             FIREBASE_HOST, path, FIREBASE_AUTH);
    AT(url, 300);

    AT("AT+HTTPPARA=\"CONTENT\",\"application/json\"", 200);

    /* Send body length and data */
    char data_cmd[32];
    snprintf(data_cmd, sizeof(data_cmd),
             "AT+HTTPDATA=%d,5000", (int)strlen(json_body));
    AT(data_cmd, 300);
    HAL_UART_Transmit(&huart2, (uint8_t*)json_body, strlen(json_body), 1000);
    HAL_Delay(500);

    AT("AT+HTTPACTION=1", 4000);   /* HTTP POST */
    AT("AT+HTTPTERM",     300);

    printf("Firebase POST: %s\r\n", path);
}
