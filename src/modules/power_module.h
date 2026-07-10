// Battery voltage via onboard ADC divider — the first real data source.
// Note: this measures the board's LiPo/USB rail. Once installed on the bike,
// the 12V system voltage will come from OBD (Phase 4) or a divider input.
#pragma once
#include "module.h"

class PowerModule : public Module {
 public:
  const char *name() const override { return "power"; }
  bool begin() override;
  void startTask() override;
};
