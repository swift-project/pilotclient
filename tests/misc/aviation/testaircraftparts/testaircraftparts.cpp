// SPDX-FileCopyrightText: Copyright (C) 2018 swift Project Community / Contributors
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-swift-pilot-client-1

//! \cond PRIVATE_TESTS
//! \file
//! \ingroup testmisc

#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

#include "test.h"

#include "misc/aviation/aircraftparts.h"
#include "misc/json.h"

using namespace swift::misc::aviation;
using namespace swift::misc::json;

namespace MiscTest
{
    //! Aircraft parts tests
    class CTestAircraftParts : public QObject
    {
        Q_OBJECT

    private slots:
        //! Test ground flag
        void groundFlag();

        //! Test that full and incremental ACCONFIG JSON is strict JSON with real booleans
        void strictJsonStrings();

    private:
        //! Test parts
        swift::misc::aviation::CAircraftParts testParts1() const;
    };

    void CTestAircraftParts::groundFlag()
    {
        const CAircraftParts ap1 = this->testParts1();
        CAircraftParts ap2(ap1);
        const QJsonObject ap1Json = ap1.toJson();
        QJsonObject ap2Json = ap2.toJson();
        QJsonObject deltaJson12 = getIncrementalObject(ap1Json, ap2Json);
        QJsonObject deltaJson21 = getIncrementalObject(ap2Json, ap1Json);
        QVERIFY2(deltaJson12.isEmpty(), "Values shall be the same");
        QVERIFY2(deltaJson21.isEmpty(), "Values shall be the same");

        ap2.setOnGround(false);
        ap2Json = ap2.toJson();
        deltaJson12 = getIncrementalObject(ap1Json, ap2Json);
        deltaJson21 = getIncrementalObject(ap2Json, ap1Json);

        QVERIFY2(deltaJson12.keys().size() == 1, "Values shall be 1");
        QVERIFY2(deltaJson21.keys().size() == 1, "Values shall be 1");
        bool deltaGnd = deltaJson12.value("on_ground").toBool(true);
        QVERIFY2(deltaGnd == false, "Values shall be false");
        deltaGnd = deltaJson21.value("on_ground").toBool(false);
        QVERIFY2(deltaGnd == true, "Values shall be false");

        ap2 = ap1;
        ap2.lights().setLandingOn(false);
        deltaJson12 = getIncrementalObject(ap1.getLights().toJson(), ap2.getLights().toJson());
        QVERIFY2(deltaJson12.size() == 1, "Expect 1 value (landing) changed");

        // same on parts object
        deltaJson12 = getIncrementalObject(ap1.toJson(), ap2.toJson());
        QVERIFY2(deltaJson12.size() == 1, "Expect 1 value (lights) changed");

        ap2.engines().setEngineOn(2, false);
        ap2Json = ap2.toJson();
        deltaJson12 = getIncrementalObject(ap1Json, ap2Json);
        QVERIFY2(deltaJson12.size() == 2, "Expect 2 value (lights, engines) changed");

        // const QString json1 = stringFromJsonObject(deltaJson12);
        // const QString json2 = stringFromJsonObject(deltaJson21);
    }

    void CTestAircraftParts::strictJsonStrings()
    {
        const CAircraftParts ap1 = this->testParts1();

        // full JSON: must parse as strict JSON, flag must be a real boolean
        const QString fullString = QJsonDocument(ap1.toFullJson()).toJson(QJsonDocument::Compact);
        QJsonParseError fullError;
        const QJsonDocument fullDoc = QJsonDocument::fromJson(fullString.toUtf8(), &fullError);
        QCOMPARE(fullError.error, QJsonParseError::NoError);
        QVERIFY(fullDoc.isObject());
        const QJsonValue fullFlag = fullDoc.object().value(CAircraftParts::attributeNameIsFullJson());
        QVERIFY2(fullFlag.isBool(), "is_full_data must be a boolean");
        QVERIFY2(fullFlag.toBool(), "full JSON must set is_full_data to true");

        // booleans are literal true/false, never 0/1
        QVERIFY(fullString.contains("\"on_ground\":true"));
        QVERIFY(fullString.contains("\"gear_down\":true"));
        QVERIFY(fullString.contains("\"spoilers_out\":false"));
        QVERIFY(fullString.contains("\"landing_on\":true"));
        QVERIFY(!fullString.contains("\"on_ground\":0"));
        QVERIFY(!fullString.contains("\"on_ground\":1"));
        QVERIFY(!fullString.contains("\"gear_down\":0"));
        QVERIFY(!fullString.contains("\"gear_down\":1"));

        // incremental JSON: a changed value shows up as a literal boolean, is_full_data is false
        CAircraftParts ap2(ap1);
        ap2.setOnGround(false);
        const QJsonObject delta = getIncrementalObject(ap1.toJson(), ap2.toJson());
        const QString deltaString = QJsonDocument(delta).toJson(QJsonDocument::Compact);
        QJsonParseError deltaError;
        const QJsonDocument deltaDoc = QJsonDocument::fromJson(deltaString.toUtf8(), &deltaError);
        QCOMPARE(deltaError.error, QJsonParseError::NoError);
        QCOMPARE(deltaString, QStringLiteral("{\"on_ground\":false}"));
        QVERIFY(deltaDoc.object().value("on_ground").isBool());

        const QString incString = QJsonDocument(ap2.toIncrementalJson()).toJson(QJsonDocument::Compact);
        QJsonParseError incError;
        const QJsonDocument incDoc = QJsonDocument::fromJson(incString.toUtf8(), &incError);
        QCOMPARE(incError.error, QJsonParseError::NoError);
        const QJsonValue incFlag = incDoc.object().value(CAircraftParts::attributeNameIsFullJson());
        QVERIFY2(incFlag.isBool(), "is_full_data must be a boolean");
        QVERIFY2(!incFlag.toBool(), "incremental JSON must set is_full_data to false");
        QVERIFY(incString.contains("\"on_ground\":false"));
    }

    CAircraftParts CTestAircraftParts::testParts1() const
    {
        const CAircraftLights lights = CAircraftLights::allLightsOn();
        CAircraftEngineList engines;
        engines.initEngines(4, true, 100);
        const bool onGround = true;
        CAircraftParts ap(lights, true, 0, false, engines, onGround);
        return ap;
    }
} // namespace MiscTest

//! main
SWIFTTEST_APPLESS_MAIN(MiscTest::CTestAircraftParts);

#include "testaircraftparts.moc"

//! \endcond
