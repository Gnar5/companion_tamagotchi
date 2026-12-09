#pragma once
#include "Arduino.h"
// sntp status for the test rig: the internet clock answered if the last configTime could reach it
enum sntp_sync_status_t { SNTP_SYNC_STATUS_RESET, SNTP_SYNC_STATUS_COMPLETED, SNTP_SYNC_STATUS_IN_PROGRESS };
inline sntp_sync_status_t sntp_get_sync_status() { return sim::sntpOk ? SNTP_SYNC_STATUS_COMPLETED : SNTP_SYNC_STATUS_RESET; }
