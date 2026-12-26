#pragma once
#include "meter.h"
#include "portal.h"

void uiSetup(const PortalInfo& p, bool canGoBack);   // the setup instructions
void uiMeter(const Config& c);                       // the usage screen
void uiUpdate(const MeterState& s);
