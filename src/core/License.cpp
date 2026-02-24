#include "License.h"
#include <QCryptographicHash>
#include <QFile>
#include <QSysInfo>
#include <QTextStream>

static const char* kProductName = "BananaFlow";
static const char* kSecret = "banana_secret_v1";

QString LicenseManager::MachineFingerprint() const {
  QString base = QString::fromUtf8(QSysInfo::machineUniqueId());
  if (base.isEmpty()) {
    base = QSysInfo::kernelType() + ":" + QSysInfo::currentCpuArchitecture();
    QString host = qEnvironmentVariable("COMPUTERNAME");
    if (host.isEmpty()) host = qEnvironmentVariable("HOSTNAME");
    base += ":" + host;
  }
  QByteArray hash = QCryptographicHash::hash(base.toUtf8(), QCryptographicHash::Sha256);
  return hash.toHex();
}

QString LicenseManager::Sign(const LicenseInfo& info) const {
  QString payload = info.product + "|" + info.expires.toString("yyyy-MM-dd") + "|" + info.machine + "|" + kSecret;
  QByteArray hash = QCryptographicHash::hash(payload.toUtf8(), QCryptographicHash::Sha256);
  return hash.toHex();
}

LicenseStatus LicenseManager::CheckLicense(const QString& path, LicenseInfo* outInfo, QString* reason) const {
  QFile file(path);
  if (!file.exists()) {
    if (reason) *reason = "license file missing";
    return LicenseStatus::Missing;
  }
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    if (reason) *reason = "license file not readable";
    return LicenseStatus::Invalid;
  }

  LicenseInfo info;
  QTextStream in(&file);
  while (!in.atEnd()) {
    QString line = in.readLine().trimmed();
    if (line.isEmpty()) continue;
    const int eq = line.indexOf('=');
    if (eq <= 0) continue;
    QString key = line.left(eq).trimmed();
    QString val = line.mid(eq + 1).trimmed();
    if (key == "product") info.product = val;
    if (key == "expires") info.expires = QDate::fromString(val, "yyyy-MM-dd");
    if (key == "machine") info.machine = val;
    if (key == "sig") info.signature = val;
  }

  if (info.product != kProductName) {
    if (reason) *reason = "product mismatch";
    return LicenseStatus::Invalid;
  }
  if (!info.expires.isValid()) {
    if (reason) *reason = "invalid expires";
    return LicenseStatus::Invalid;
  }
  if (info.expires < QDate::currentDate()) {
    if (reason) *reason = "license expired";
    return LicenseStatus::Expired;
  }

  QString machine = MachineFingerprint();
  if (info.machine != machine) {
    if (reason) *reason = "machine mismatch";
    return LicenseStatus::WrongMachine;
  }

  QString expected = Sign(info);
  if (expected.toLower() != info.signature.toLower()) {
    if (reason) *reason = "signature invalid";
    return LicenseStatus::Invalid;
  }

  if (outInfo) *outInfo = info;
  if (reason) *reason = "ok";
  return LicenseStatus::Valid;
}
