/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QUuid>
#include <QtTest/QTest>
#include <QWKCore/private/qwkwindows_p.h>

#include <optional>

using namespace Qt::StringLiterals;

class WindowsRegistryTest final : public QObject {
    Q_OBJECT
public:
    WindowsRegistryTest() = default;
    ~WindowsRegistryTest() override;

    QString subKey;
    HKEY key = nullptr;

    [[nodiscard]] const wchar_t *keyName() const {
        return reinterpret_cast<const wchar_t *>(subKey.utf16());
    }

    template <typename Value>
    static QByteArray bytes(Value value) {
        return QByteArray(reinterpret_cast<const char *>(&value), sizeof(value));
    }

private Q_SLOTS:
    void init() {
        // A unique leaf under HKCU, never a system personalization key.
        subKey = u"Software\\QWindowKitRegistryTest-\u6d4b\u8bd5-"_s +
                 QUuid::createUuid().toString(QUuid::WithoutBraces);
        QCOMPARE(::RegCreateKeyExW(HKEY_CURRENT_USER, keyName(), 0, nullptr, REG_OPTION_VOLATILE,
                                   KEY_READ | KEY_WRITE, nullptr, &key, nullptr),
                 LSTATUS(ERROR_SUCCESS));
    }

    void cleanup() {
        if (key) {
            const auto status = ::RegCloseKey(key);
            key = nullptr;
            // The leaf is removed even if the test fails to close its own handle.
            const auto removed = ::RegDeleteKeyW(HKEY_CURRENT_USER, keyName());
            QCOMPARE(status, LSTATUS(ERROR_SUCCESS));
            QCOMPARE(removed, LSTATUS(ERROR_SUCCESS));
        }
    }

    void readValue_data() {
        QTest::addColumn<quint32>("type");
        QTest::addColumn<QByteArray>("data");
        QTest::addColumn<bool>("valid");
        QTest::addColumn<quint32>("expected");
        QTest::newRow("zero") << quint32(REG_DWORD) << bytes<DWORD>(0) << true << quint32(0);
        QTest::newRow("nonzero") << quint32(REG_DWORD) << bytes<DWORD>(42) << true << quint32(42);
        QTest::newRow("high-bit") << quint32(REG_DWORD) << bytes<DWORD>(0x80000000u) << true
                                  << quint32(0x80000000u);
        QTest::newRow("all-bits") << quint32(REG_DWORD) << bytes<DWORD>(0xffffffffu) << true
                                  << quint32(0xffffffffu);
        QTest::newRow("string") << quint32(REG_SZ) << "A\0\0\0"_ba << false << quint32(0);
        QTest::newRow("binary") << quint32(REG_BINARY) << bytes<DWORD>(42) << false << quint32(0);
        QTest::newRow("qword-zero")
            << quint32(REG_QWORD) << bytes<ULONGLONG>(0) << true << quint32(0);
        QTest::newRow("qword-value")
            << quint32(REG_QWORD) << bytes<ULONGLONG>(42) << true << quint32(42);
        QTest::newRow("qword-dword-max") << quint32(REG_QWORD) << bytes<ULONGLONG>(0xffffffffull)
                                         << true << quint32(0xffffffffu);
        // A value beyond the DWORD range is rejected instead of truncated.
        QTest::newRow("qword-out-of-range")
            << quint32(REG_QWORD) << bytes<ULONGLONG>(0x100000000ull) << false << quint32(0);
        QTest::newRow("short-qword")
            << quint32(REG_QWORD) << bytes<DWORD>(42) << false << quint32(0);
        QTest::newRow("short-dword")
            << quint32(REG_DWORD) << QByteArray(2, '\1') << false << quint32(0);
        QTest::newRow("oversized-dword")
            << quint32(REG_DWORD) << QByteArray(8, '\1') << false << quint32(0);
        QTest::newRow("empty-dword") << quint32(REG_DWORD) << QByteArray() << false << quint32(0);
    }

    void readValue() {
        QFETCH(quint32, type);
        QFETCH(QByteArray, data);
        QFETCH(bool, valid);
        QFETCH(quint32, expected);
        static const wchar_t name[] = L"value-\u503c";
        QCOMPARE(::RegSetValueExW(key, name, 0, type,
                                  reinterpret_cast<const BYTE *>(data.constData()),
                                  DWORD(data.size())),
                 LSTATUS(ERROR_SUCCESS));
        const auto value = QWK::Private::readRegistryDword(HKEY_CURRENT_USER, keyName(), name);
        QCOMPARE(value.has_value(), valid);
        if (value)
            QCOMPARE(quint32(*value), expected);
    }

    void missingKey() {
        const auto missing = subKey + u"\\missing"_s;
        QVERIFY(!QWK::Private::readRegistryDword(
            HKEY_CURRENT_USER, reinterpret_cast<const wchar_t *>(missing.utf16()), L"value"));
    }

    void missingValue() {
        QVERIFY(!QWK::Private::readRegistryDword(HKEY_CURRENT_USER, keyName(), L"missing"));
    }

    void observesChanges() {
        for (DWORD expected : {DWORD(17), DWORD(0)}) {
            QCOMPARE(::RegSetValueExW(key, L"value", 0, REG_DWORD,
                                      reinterpret_cast<const BYTE *>(&expected), sizeof(expected)),
                     LSTATUS(ERROR_SUCCESS));
            const auto actual =
                QWK::Private::readRegistryDword(HKEY_CURRENT_USER, keyName(), L"value");
            QCOMPARE(actual, std::optional{expected});
        }
        QCOMPARE(::RegDeleteValueW(key, L"value"), LSTATUS(ERROR_SUCCESS));
        QVERIFY(!QWK::Private::readRegistryDword(HKEY_CURRENT_USER, keyName(), L"value"));
    }

private:
    Q_DISABLE_COPY_MOVE(WindowsRegistryTest)
};

WindowsRegistryTest::~WindowsRegistryTest() = default;

/*
 * QTEST_APPLESS_MAIN of Qt 6.12 passes no argument for the variadic parameter of an internal
 * macro, which -Wpedantic reports before C++20. The test therefore defines main() itself.
 */
QTEST_APPLESS_MAIN(WindowsRegistryTest)

#include "tst_windowsregistry.moc"
