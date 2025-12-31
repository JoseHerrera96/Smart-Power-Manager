#include <chrono>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>

// Simple simulation of power modes and battery discharge.

enum class PowerState { High, Low, Hibernate };

struct ModeConfig {
    PowerState state;
    std::string name;
    double sampleIntervalSec;
    double activeCurrentmA;
    double sleepCurrentmA;
    double cpuFreqMHz;
};

class Battery {
  public:
    Battery(double startPercent, double capacitymAh)
        : percent_(startPercent), capacitymAh_(capacitymAh), consumedmAh_(0.0) {}

    double level() const { return percent_; }

    void discharge(double currentmA, double durationSec) {
        const double usedmAh = currentmA * (durationSec / 3600.0);
        consumedmAh_ += usedmAh;
        percent_ -= (usedmAh / capacitymAh_) * 100.0;
        if (percent_ < 0.0) percent_ = 0.0;
    }

    bool depleted() const { return percent_ <= 0.0; }

    double consumed() const { return consumedmAh_; }

  private:
    double percent_;
    double capacitymAh_;
    double consumedmAh_;
};

class PowerScheduler {
  public:
    PowerScheduler() {
        modes_[PowerState::High] = {PowerState::High, "High Performance", 1.0, 120.0, 20.0, 240.0};
        modes_[PowerState::Low] = {PowerState::Low, "Power Save", 10.0, 40.0, 8.0, 120.0};
        modes_[PowerState::Hibernate] = {PowerState::Hibernate, "Emergency Hibernate", 300.0, 5.0, 1.0, 24.0};
    }

    PowerState selectMode(double batteryPercent) const {
        if (batteryPercent > 70.0) return PowerState::High;
        if (batteryPercent > 20.0) return PowerState::Low;
        return PowerState::Hibernate;
    }

    const ModeConfig &config(PowerState state) const { return modes_.at(state); }

  private:
    std::map<PowerState, ModeConfig> modes_;
};

struct RuntimeStats {
    double timeHighSec = 0.0;
    double timeLowSec = 0.0;
    double timeHibernateSec = 0.0;
};

void logHeader() {
    std::cout << "t(s)  batt(%)  mode              event" << std::endl;
    std::cout << "------------------------------------------" << std::endl;
}

void logEvent(int t, double batt, const ModeConfig &cfg, const std::string &evt) {
    std::cout << std::setw(4) << t << "  " << std::setw(7) << std::fixed << std::setprecision(1) << batt << "  "
              << std::setw(16) << cfg.name << "  " << evt << std::endl;
}

int main() {
    Battery battery(/*startPercent*/ 100.0, /*capacitymAh*/ 2000.0);
    PowerScheduler scheduler;
    RuntimeStats stats;

    const int simDurationSec = 600;  // 10 minutes of simulated time
    double nextSampleHigh = 0.0;
    double nextSampleLow = 0.0;
    double nextSampleHibernate = 0.0;

    logHeader();

    for (int t = 0; t < simDurationSec && !battery.depleted(); ++t) {
        const double batt = battery.level();
        const PowerState state = scheduler.selectMode(batt);
        const ModeConfig &cfg = scheduler.config(state);

        bool shouldSample = false;
        if (state == PowerState::High && t >= nextSampleHigh) {
            shouldSample = true;
            nextSampleHigh = t + cfg.sampleIntervalSec;
        } else if (state == PowerState::Low && t >= nextSampleLow) {
            shouldSample = true;
            nextSampleLow = t + cfg.sampleIntervalSec;
        } else if (state == PowerState::Hibernate && t >= nextSampleHibernate) {
            shouldSample = true;  // Simulate a rare external interrupt wakeup
            nextSampleHibernate = t + cfg.sampleIntervalSec;
        }

        // Active window is short; rest of the second is sleep.
        const double activeWindowSec = shouldSample ? 0.2 : 0.0;
        const double sleepWindowSec = 1.0 - activeWindowSec;

        // Discharge battery based on active and sleep periods.
        battery.discharge(cfg.activeCurrentmA, activeWindowSec);
        battery.discharge(cfg.sleepCurrentmA, sleepWindowSec);

        // Track time spent per state.
        switch (state) {
            case PowerState::High:
                stats.timeHighSec += 1.0;
                break;
            case PowerState::Low:
                stats.timeLowSec += 1.0;
                break;
            case PowerState::Hibernate:
                stats.timeHibernateSec += 1.0;
                break;
        }

        if (shouldSample) {
            std::string evt;
            if (state == PowerState::High)
                evt = "TX@1s, CPU " + std::to_string(static_cast<int>(cfg.cpuFreqMHz)) + "MHz";
            else if (state == PowerState::Low)
                evt = "TX@10s, Light Sleep";
            else
                evt = "Wake IRQ, Deep Sleep";
            logEvent(t, battery.level(), cfg, evt);
        }

        if (battery.depleted()) {
            logEvent(t, battery.level(), cfg, "Battery depleted");
            break;
        }
    }

    const double totalHours = (stats.timeHighSec + stats.timeLowSec + stats.timeHibernateSec) / 3600.0;
    const double totalConsumed = battery.consumed();

    std::cout << "\nSummary" << std::endl;
    std::cout << "-------" << std::endl;
    std::cout << "Battery remaining: " << std::fixed << std::setprecision(2) << battery.level() << "%" << std::endl;
    std::cout << "Consumed: " << totalConsumed << " mAh over " << totalHours << " h" << std::endl;
    std::cout << "Time High: " << stats.timeHighSec << " s" << std::endl;
    std::cout << "Time Low: " << stats.timeLowSec << " s" << std::endl;
    std::cout << "Time Hibernate: " << stats.timeHibernateSec << " s" << std::endl;

    return 0;
}
