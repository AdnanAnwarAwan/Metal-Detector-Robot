#pragma once
void GSM_Init(void);
void GSM_SendSMS(const char *message);
void GSM_PostFirebase(const char *path, const char *json_body);
