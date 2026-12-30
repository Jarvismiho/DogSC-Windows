#pragma once
#include "AppSettingsController.h"

namespace dogsc {
// Only polls initiated here can prompt. Manual checks stay in the About page.
class UpdateSchedule {
  public:
    bool poll(AppSettingsController &settings, qint64 nowSeconds, bool idle) {
        if (!settings.autoCheckUpdates()) {
            m_requested = false;
            m_nextCheck = 0;
            return false;
        }
        if (!idle || settings.checkingUpdates() || settings.downloadingUpdate())
            return false;
        if (m_requested) {
            m_requested = false;
            if (settings.updateAvailable() && settings.downloadedUpdatePath().isEmpty())
                return true;
        }
        if (nowSeconds >= m_nextCheck) {
            m_nextCheck = nowSeconds + 24 * 60 * 60;
            m_requested = true;
            settings.checkForUpdates();
        }
        return false;
    }

  private:
    qint64 m_nextCheck = 0;
    bool m_requested = false;
};
} // namespace dogsc
