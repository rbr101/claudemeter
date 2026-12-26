#pragma once
#include "config.h"

// Setup over the meter's own Wi-Fi network: a page for Wi-Fi, token and settings.
struct PortalInfo { String ssid, password; };
PortalInfo portalStart(const Config& current);
void       portalLoop();
