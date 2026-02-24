#pragma once
#include <QString>
#include <QDate>

enum class LicenseStatus {
  Valid,
  Missing,
  Invalid,
  Expired,
  WrongMachine
};

struct LicenseInfo {
  QString product;
  QDate expires;
  QString machine;
  QString signature;
};

class LicenseManager {
public:
  LicenseStatus CheckLicense(const QString& path, LicenseInfo* outInfo, QString* reason) const;
  QString MachineFingerprint() const;
  QString Sign(const LicenseInfo& info) const;
};
