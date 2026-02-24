#include "core/License.h"
#include <QCoreApplication>
#include <QFile>
#include <QTextStream>
#include <iostream>

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  if (argc < 3) {
    std::cout << "Usage: license_gen <YYYY-MM-DD> <output.lic>\n";
    return 1;
  }

  QString expires = argv[1];
  QString outPath = argv[2];

  LicenseManager lm;
  LicenseInfo info;
  info.product = "BananaFlow";
  info.expires = QDate::fromString(expires, "yyyy-MM-dd");
  info.machine = lm.MachineFingerprint();
  info.signature = lm.Sign(info);

  if (!info.expires.isValid()) {
    std::cout << "Invalid date format. Use YYYY-MM-DD.\n";
    return 1;
  }

  QFile file(outPath);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    std::cout << "Failed to write file.\n";
    return 1;
  }

  QTextStream out(&file);
  out << "product=" << info.product << "\n";
  out << "expires=" << info.expires.toString("yyyy-MM-dd") << "\n";
  out << "machine=" << info.machine << "\n";
  out << "sig=" << info.signature << "\n";
  out.flush();

  std::cout << "License written to " << outPath.toStdString() << "\n";
  return 0;
}
