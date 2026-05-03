/**
 * @file    gps.c
 * @brief   u-blox NEO-M8N GPS — NMEA GPRMC sentence parser
 *
 * u-blox NEO-M8N specifications:
 *   Accuracy:       2.5m CEP (50% probability)
 *   Cold start:     26s typical
 *   Hot start:      1s
 *   Update rate:    1Hz default (configurable to 10Hz)
 *   Interface:      UART 9600 baud, NMEA 0183
 *   Sensitivity:    -167dBm tracking
 *
 * Parses $GPRMC sentences (Recommended Minimum Navigation Information)
 * Format: $GPRMC,HHMMSS,A,LLLL.LL,a,YYYYY.YY,a,x.x,x.x,DDMMYY,x.x,a*hh
 *
 * @author  Adnan Anwar Awan
 */

#include "gps.h"
#include "main.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

extern UART_HandleTypeDef huart3;

/* ── Latest valid GPS fix ─────────────────────────────────────────────── */
static GPS_Data_t latest = { .latitude = 0.0f, .longitude = 0.0f,
                              .valid = false, .speed_knots = 0.0f };

/* ── UART receive buffer — filled byte by byte via interrupt ───────────── */
static char     line[128];
static uint8_t  byte_buf[1];
static uint8_t  line_idx = 0;

/* ── NMEA field extraction helper ──────────────────────────────────────── */
static float NMEAtoDeg(float nmea_coord) {
    /* NMEA: DDDMM.MMMM → decimal degrees = DDD + MM.MMMM/60 */
    int   degrees = (int)(nmea_coord / 100);
    float minutes = nmea_coord - degrees * 100;
    return degrees + minutes / 60.0f;
}

/* ─────────────────────────────────────────────────────────────────────────
 * Parse a complete $GPRMC sentence
 * ───────────────────────────────────────────────────────────────────────── */
static void ParseGPRMC(char *sentence) {
    /* Make a working copy — strtok modifies the string */
    char buf[128];
    strncpy(buf, sentence, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    char  *tok   = strtok(buf, ",");
    int    field = 0;
    float  raw_lat = 0.0f, raw_lon = 0.0f;
    char   lat_dir = 'N', lon_dir = 'E';
    float  speed   = 0.0f;

    while (tok != NULL && field <= 8) {
        switch (field) {
            case 0: /* $GPRMC — ignore */       break;
            case 1: /* HHMMSS.ss — time */      break;
            case 2: /* A=valid, V=invalid */
                if (tok[0] != 'A') return;   /* Discard invalid fix */
                break;
            case 3: raw_lat = atof(tok);        break;
            case 4: lat_dir = tok[0];           break;
            case 5: raw_lon = atof(tok);        break;
            case 6: lon_dir = tok[0];           break;
            case 7: speed   = atof(tok);        break;
        }
        tok = strtok(NULL, ",");
        field++;
    }

    /* Convert NMEA DDDMM.MMMM to decimal degrees */
    latest.latitude    = NMEAtoDeg(raw_lat);
    latest.longitude   = NMEAtoDeg(raw_lon);
    latest.speed_knots = speed;
    latest.valid       = true;

    if (lat_dir == 'S') latest.latitude  *= -1.0f;
    if (lon_dir == 'W') latest.longitude *= -1.0f;
}

/* ─────────────────────────────────────────────────────────────────────────
 * UART receive callback — collects NMEA lines character by character
 * ───────────────────────────────────────────────────────────────────────── */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance != USART3) return;

    char ch = (char)byte_buf[0];

    if (ch == '\n') {
        /* End of NMEA sentence — null-terminate and parse */
        line[line_idx] = '\0';
        if (strncmp(line, "$GPRMC", 6) == 0) {
            ParseGPRMC(line);
        }
        line_idx = 0;
    } else if (ch != '\r' && line_idx < sizeof(line) - 1) {
        line[line_idx++] = ch;
    }

    /* Re-arm UART interrupt for next byte */
    HAL_UART_Receive_IT(&huart3, byte_buf, 1);
}

void GPS_Init(void) {
    HAL_UART_Receive_IT(&huart3, byte_buf, 1);
    printf("GPS: waiting for fix...\r\n");
}

GPS_Data_t GPS_GetLatest(void) {
    return latest;
}
