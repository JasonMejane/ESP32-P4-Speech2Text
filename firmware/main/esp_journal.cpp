// SPDX-License-Identifier: Apache-2.0
#include "esp_journal.hpp"

#include "esp_log.h"

static const char *TAG = "app";

void EspJournal::info(const char *message) { ESP_LOGI(TAG, "%s", message); }
void EspJournal::warn(const char *message) { ESP_LOGW(TAG, "%s", message); }
void EspJournal::error(const char *message) { ESP_LOGE(TAG, "%s", message); }
