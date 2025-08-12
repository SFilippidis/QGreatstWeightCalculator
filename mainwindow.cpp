// MainWindow's implementation.

// Copyright (C) 2011-2025 Stavros Filippidis
// Contact: stavros@filippidis.name

// This file is part of QGreatstWeightCalculator.

// QGreatstWeightCalculator is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// QGreatstWeightCalculator is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// You should have received a copy of the GNU General Public License
// along with QGreatstWeightCalculator.  If not, see <http://www.gnu.org/licenses/>.

#include "mainwindow.h"
#include "ui_mainwindow.h"

namespace {
    constexpr const char* DATA_FILE_NAME = "/QGreatstWeightCalculator.json";

    // JSON keys
    constexpr const char* KEY_DATE_TIME = "dateTime";
    constexpr const char* KEY_NAME = "name";
    constexpr const char* KEY_GENDER = "gender";
    constexpr const char* KEY_AGE = "age";
    constexpr const char* KEY_HEIGHT = "height";
    constexpr const char* KEY_WEIGHT = "weight";
    constexpr const char* KEY_BMI = "bmi";
    constexpr const char* KEY_IDEAL_WEIGHT = "idealWeight";
    constexpr const char* KEY_ACTIVITY = "activity";

    // BMI thresholds
    constexpr double BMI_UNDERWEIGHT = 18.5;
    constexpr double BMI_NORMAL = 25.0;
    constexpr double BMI_OVERWEIGHT = 30.0;

    // Ideal weight factors
    constexpr double IDEAL_WEIGHT_LOW_FACTOR = 18.5;
    constexpr double IDEAL_WEIGHT_HIGH_FACTOR = 24.99999;

    // BMR coefficients (Male)
    constexpr double BMR_MALE_BASE = 66.0;
    constexpr double BMR_MALE_WEIGHT_COEFF = 13.70;
    constexpr double BMR_MALE_HEIGHT_COEFF = 5.00;
    constexpr double BMR_MALE_AGE_COEFF = 6.80;

    // BMR coefficients (Female)
    constexpr double BMR_FEMALE_BASE = 655.0;
    constexpr double BMR_FEMALE_WEIGHT_COEFF = 9.60;
    constexpr double BMR_FEMALE_HEIGHT_COEFF = 1.80;
    constexpr double BMR_FEMALE_AGE_COEFF = 4.70;

    // Activity multipliers
    constexpr double ACTIVITY_LITTLE = 1.20;
    constexpr double ACTIVITY_LIGHT = 1.375;
    constexpr double ACTIVITY_MODERATE = 1.55;
    constexpr double ACTIVITY_HEAVY = 1.725;
    constexpr double ACTIVITY_VERY_HEAVY = 1.90;
}

void displayInformationMessage(QString infoText, QString title, QMessageBox::Icon icon)
{
    QMessageBox msgBox;
#if defined(Q_OS_WIN)
    msgBox.setWindowTitle(title);
    msgBox.setText(infoText);
#else
    msgBox.setText(title);
    msgBox.setInformativeText(infoText);
#endif
    msgBox.setStandardButtons(QMessageBox::Ok);
    msgBox.setDefaultButton(QMessageBox::Ok);
    msgBox.setIcon(icon);
    msgBox.exec();
} // end displayInformationMessage

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    m_ui(new Ui::MainWindow),
    m_doesDataFileExist(false)
{
    m_ui->setupUi(this);
    m_ui->pushButtonSave->setEnabled(false);
    populate_history();
    setUnifiedTitleAndToolBarOnMac(true);
    setWindowTitle("QGreatstWeightCalculator");
    connect(m_ui->actionAbout_QGreatstWeightCalculator, &QAction::triggered, this, &MainWindow::about);
    connect(m_ui->actionAbout_Qt, &QAction::triggered, qApp, &QApplication::aboutQt);
    connect(m_ui->pushButtonResetData, &QPushButton::clicked, this, &MainWindow::resetData);
    connect(m_ui->pushButtonCalculate, &QPushButton::clicked, this, &MainWindow::calculate);
    connect(m_ui->pushButtonSave, &QPushButton::clicked, this, &MainWindow::saveData);
    connect(m_ui->pushButtonExit, &QPushButton::clicked, this, &MainWindow::exitApplication);
} // end MainWindow::MainWindow

void MainWindow::populate_history()
{
    QString filename = QDir::homePath() + DATA_FILE_NAME;
    QFile dataFile(filename);

    if (!dataFile.exists() || !dataFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        // If file doesn't exist or can't be opened, reset to default values
        m_name = "";
        m_weight = 80.0;
        m_height = 180.0;
        m_age = 40.0;
        m_gender_index = 0;
        m_activity_index = 0;
        m_doesDataFileExist = false;
        updateUiFields();
        m_ui->textBrowser_3->setText("No history data found.");
        return;
    }

    m_doesDataFileExist = true;
    QJsonDocument doc = QJsonDocument::fromJson(dataFile.readAll());
    dataFile.close();

    if (!doc.isArray()) {
        // Handle case where JSON is not an array
        updateUiFields();
        m_ui->textBrowser_3->setText("History data is corrupted.");
        return;
    }

    QJsonArray historyArray = doc.array();
    QString dataFromFileInHTML = "<center><table border='1'><tr><td><center><b>Date and time</b></center></td><td><center><b>Name</b></center></td><td><center><b>Gender</b></center></td><td><center><b>Age (years)</b></center></td><td><center><b>Height (m)</b></center></td><td><center><b>Weight (kg)</b></center></td><td><center><b>Body mass index</b></center></td><td><center><b>Ideal weight (kg)</b></center></td></tr>";

    for (const QJsonValue &value : std::as_const(historyArray)) {
        QJsonObject record = value.toObject();
        dataFromFileInHTML += "<tr><td><center>" + record[KEY_DATE_TIME].toString() + "</center></td>"
                            + "<td><center>" + record[KEY_NAME].toString() + "</center></td>"
                            + "<td><center>" + record[KEY_GENDER].toString() + "</center></td>"
                            + "<td><center>" + QString::number(record[KEY_AGE].toDouble(), 'f', 2) + "</center></td>"
                            + "<td><center>" + QString::number(record[KEY_HEIGHT].toDouble(), 'f', 2) + "</center></td>"
                            + "<td><center>" + QString::number(record[KEY_WEIGHT].toDouble(), 'f', 2) + "</center></td>"
                            + "<td><center>" + QString::number(record[KEY_BMI].toDouble(), 'f', 2) + "</center></td>"
                            + "<td><center>" + record[KEY_IDEAL_WEIGHT].toString() + "</center></td></tr>";
    }

    dataFromFileInHTML += "</table></center>";
    m_ui->textBrowser_3->setText(dataFromFileInHTML);

    if (!historyArray.isEmpty()) {
        QJsonObject lastRecord = historyArray.last().toObject();
        m_name = lastRecord[KEY_NAME].toString();
        m_gender_index = (lastRecord[KEY_GENDER].toString() == "male") ? 0 : 1;
        m_height = lastRecord[KEY_HEIGHT].toDouble() * 100.0;
        m_weight = lastRecord[KEY_WEIGHT].toDouble();
        m_age = lastRecord[KEY_AGE].toDouble();
        m_activity_index = lastRecord[KEY_ACTIVITY].toInt();
    }

    updateUiFields();
} // end MainWindow::populate_history

void MainWindow::create_history()
{
    QString filename = QDir::homePath() + DATA_FILE_NAME;
    QFile dataFile(filename);

    QJsonArray historyArray;
    if (dataFile.exists() && dataFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QJsonDocument existingDoc = QJsonDocument::fromJson(dataFile.readAll());
        if (existingDoc.isArray()) {
            historyArray = existingDoc.array();
        }
        dataFile.close();
    }

    QJsonObject newRecord;
    newRecord[KEY_DATE_TIME] = QDateTime::currentDateTime().toString(Qt::ISODate);
    newRecord[KEY_NAME] = m_ui->name->text();
    newRecord[KEY_GENDER] = (m_ui->comboBoxGender->currentIndex() == 0) ? "male" : "female";
    newRecord[KEY_AGE] = m_ui->doubleSpinBoxAge->value();
    double height = m_ui->doubleSpinBoxHeight->value() / 100.0;
    newRecord[KEY_HEIGHT] = height;
    double weight = m_ui->doubleSpinBoxWeight->value();
    newRecord[KEY_WEIGHT] = weight;
    newRecord[KEY_BMI] = weight / (height * height);
    newRecord[KEY_ACTIVITY] = m_ui->comboBoxActivity->currentIndex();
    double idealWeightLow = IDEAL_WEIGHT_LOW_FACTOR * height * height;
    double idealWeightHigh = IDEAL_WEIGHT_HIGH_FACTOR * height * height;
    newRecord[KEY_IDEAL_WEIGHT] = QString("from %1 to %2").arg(idealWeightLow, 0, 'f', 1).arg(idealWeightHigh, 0, 'f', 1);

    historyArray.append(newRecord);

    QJsonDocument newDoc(historyArray);

    if (!dataFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QString datafileErrorInfoText = "File could not be opened for writing. Your data was not saved!";
        QString datafileErrorTitle = "Error with the results' file";
        displayInformationMessage(datafileErrorInfoText, datafileErrorTitle, QMessageBox::Critical);
        return;
    }

    dataFile.write(newDoc.toJson());
    dataFile.close();

    if (!m_doesDataFileExist) {
        QString writingDataInfoText = "File QGreatstWeightCalculator.json was created and your data is saved.<br><br>File QGreatstWeightCalculator.json exists in your home directory. To delete all saved data, delete the file QGreatstWeightCalculator.json.<BR><BR>This window will not appear again (in the following savings).<br><br>The location of the file is:<BR><BR>";
        writingDataInfoText += filename;
        QString writingDataTitle = "Data file created";
        displayInformationMessage(writingDataInfoText, writingDataTitle, QMessageBox::Information);
    }
} // end MainWindow::create_history

MainWindow::~MainWindow()
{
    delete m_ui;
} // end MainWindow::~MainWindow

void MainWindow::about()
{
    QString licenceAndInfoText = "QGreatstWeightCalculator. Version 2.0. A program for weight related calculations.<BR><BR>Copyright (C) 2011-2025 Stavros Filippidis<BR>author's email: <A HREF='mailto:stavros@filippidis.name'>stavros@filippidis.name</A><BR>author's website: <A HREF='https://www.filippidis.name/'>https://www.filippidis.name/</A><BR>GitHub repo: <A HREF='https://github.com/SFilippidis/QGreatstWeightCalculator'>https://github.com/SFilippidis/QGreatstWeightCalculator</A><BR><BR>QGreatstWeightCalculator is free software: you can redistribute it and/or modify<BR>it under the terms of the GNU General Public License as published by<BR>the Free Software Foundation, either version 3 of the License, or<BR>(at your option) any later version.<BR><BR>QGreatstWeightCalculator is distributed in the hope that it will be useful,<BR>but WITHOUT ANY WARRANTY; without even the implied warranty of<BR>MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the<BR>GNU General Public License for more details.<BR><BR>You should have received a copy of the GNU General Public License<br>along with QGreatstWeightCalculator.  If not, see <A HREF='http://www.gnu.org/licenses/'>http://www.gnu.org/licenses/</A>.<BR>";
    QString licenceTitle = "About QGreatstWeightCalculator";
    displayInformationMessage(licenceAndInfoText, licenceTitle, QMessageBox::NoIcon);
} // end MainWindow::about

void MainWindow::updateUiFields()
{
    m_ui->name->setText(m_name);
    m_ui->doubleSpinBoxWeight->setValue(m_weight);
    m_ui->doubleSpinBoxHeight->setValue(m_height);
    m_ui->doubleSpinBoxAge->setValue(m_age);
    m_ui->comboBoxGender->setCurrentIndex(m_gender_index);
    m_ui->comboBoxActivity->setCurrentIndex(m_activity_index);
    m_ui->results->setText("Results will appear here!");
    m_ui->pushButtonSave->setEnabled(false);
} // end MainWindow::updateUiFields

void MainWindow::resetData()
{
    updateUiFields();
} // end MainWindow::resetData

void MainWindow::calculate()
{
    QString results = "Here are your results (approximately):<br>";
    results += "<ul><li>Your body mass index is <b>";
    double weight = m_ui->doubleSpinBoxWeight->value();
    double height = m_ui->doubleSpinBoxHeight->value()/100.0;
    double bmi = weight/(height*height);
    results += QString::number(bmi,'f',2);
    results += "</b>, so your standard weight status category is <b>";
    if (bmi < BMI_UNDERWEIGHT) {
        results += "underweight";
    } else if ((bmi >= BMI_UNDERWEIGHT) && (bmi < BMI_NORMAL)) {
        results += "normal";
    } else if ((bmi >= BMI_NORMAL) && (bmi < BMI_OVERWEIGHT)) {
        results += "overweight";
    } else if (bmi >= BMI_OVERWEIGHT) {
        results += "obese";
    } // end if
    results += "</b>.</li><br>";
    results += "<li>Based on your height, your normal weight range is <b>from ";
    double idealWeightLow = IDEAL_WEIGHT_LOW_FACTOR * height * height;
    results += QString::number(idealWeightLow,'f',1);
    results += " to ";
    double idealWeightHigh = IDEAL_WEIGHT_HIGH_FACTOR * height * height;
    results += QString::number(idealWeightHigh,'f',1);
    results += " kg</b>.</li><br>";
    double kcal = 0.0;
    double age = m_ui->doubleSpinBoxAge->value();
    int gender = m_ui->comboBoxGender->currentIndex();
    if (gender == 0) {
        kcal = BMR_MALE_BASE + weight * BMR_MALE_WEIGHT_COEFF + height * BMR_MALE_HEIGHT_COEFF * 100.0 - age * BMR_MALE_AGE_COEFF; // male
    } else {
        kcal = BMR_FEMALE_BASE + weight * BMR_FEMALE_WEIGHT_COEFF + height * BMR_FEMALE_HEIGHT_COEFF * 100.0 - age * BMR_FEMALE_AGE_COEFF; // female
    } // end if
    int activity = m_ui->comboBoxActivity->currentIndex();
    switch (activity) {
        case 0: // no exercise
            break;
        case 1: // little exercise
            kcal *= ACTIVITY_LITTLE;
            break;
        case 2: // light exercise (1-3 days per week)
            kcal *= ACTIVITY_LIGHT;
            break;
        case 3: // moderate exercise (3-5 days per week)
            kcal *= ACTIVITY_MODERATE;
            break;
        case 4: // heavy exercise (6-7 days per week)
            kcal *= ACTIVITY_HEAVY;
            break;
        case 5: // very heavy exercise (twice per day, extra heavy workouts)
            kcal *= ACTIVITY_VERY_HEAVY;
            break;
    } // end switch
    results += "<li> Based on the data you entered, to maintain your current weight you need <b>";
    results += QString::number((kcal),'f',0);
    results += " Calories (kCal)</b> per day.</li>";
    m_ui->results->setText(results);
    m_ui->pushButtonSave->setEnabled(true);
} // end MainWindow::calculate

void MainWindow::saveData()
{
    create_history();
    m_ui->pushButtonSave->setEnabled(false);
    populate_history();
} // end MainWindow::saveData

void MainWindow::exitApplication()
{
    QApplication::quit();
} // end MainWindow::exitApplication
