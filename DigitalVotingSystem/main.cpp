#include <QApplication>
#include <QMainWindow>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTextEdit>
#include <QMessageBox>
#include <QComboBox>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QDialog>
#include <QLineEdit>
#include <QFormLayout>
#include <QListWidget>
#include <QCheckBox>
#include <QButtonGroup>
#include <string>
#include <unordered_map>
#include <vector>
#include <queue>
#include <stack>
#include <algorithm>
#include <map>

using namespace std;

// Data Objects
struct PollingStation {
    int stationID;
    string name;
    string location;
    PollingStation* next;
    PollingStation(int id, const string& n, const string& loc) : stationID(id), name(n), location(loc), next(nullptr) {}
};

struct Voter {
    int voterID;
    string name;
    string cnic;
    string password;
    bool voteCasted;
    int candidateID;
    int pollingStationID;
};

struct Candidate {
    int candidateID;
    string name;
    string party;
    int voteCount;
};

// Singly Linked List Node
struct Node {
    enum Type { VOTER, CANDIDATE, POLLING_STATION };
    Type type;
    union {
        Voter* voter;
        Candidate* candidate;
        PollingStation* pollingStation;
    };
    Node* next;
    Node(Voter* v) : type(VOTER), voter(v), next(nullptr) {}
    Node(Candidate* c) : type(CANDIDATE), candidate(c), next(nullptr) {}
    Node(PollingStation* ps) : type(POLLING_STATION), pollingStation(ps), next(nullptr) {}
    ~Node() {
        if (type == VOTER && voter) delete voter;
        if (type == CANDIDATE && candidate) delete candidate;
        if (type == POLLING_STATION && pollingStation) delete pollingStation;
    }
};

// Custom Dialog for Voter Registration
class VoterRegistrationDialog : public QDialog {
    Q_OBJECT
public:
    VoterRegistrationDialog(QWidget* parent = nullptr, Node* stationList = nullptr) : QDialog(parent), stationList(stationList) {
        setWindowTitle("Register Voter");
        QFormLayout* formLayout = new QFormLayout(this);

        voterIDEdit = new QLineEdit(this);
        voterIDEdit->setValidator(new QIntValidator(1, 999999, this));
        nameEdit = new QLineEdit(this);
        cnicEdit = new QLineEdit(this);
        passwordEdit = new QLineEdit(this);
        passwordEdit->setEchoMode(QLineEdit::Password);
        pollingStationCombo = new QComboBox(this);

        Node* current = stationList;
        while (current) {
            if (current->type == Node::POLLING_STATION) {
                pollingStationCombo->addItem(QString("%1: %2").arg(current->pollingStation->stationID).arg(QString::fromStdString(current->pollingStation->name)), current->pollingStation->stationID);
            }
            current = current->next;
        }

        formLayout->addRow("Voter ID:", voterIDEdit);
        formLayout->addRow("Name:", nameEdit);
        formLayout->addRow("CNIC (13 digits):", cnicEdit);
        formLayout->addRow("Password:", passwordEdit);
        formLayout->addRow("Polling Station:", pollingStationCombo);

        QHBoxLayout* buttonLayout = new QHBoxLayout();
        QPushButton* registerBtn = new QPushButton("Register", this);
        QPushButton* cancelBtn = new QPushButton("Cancel", this);
        registerBtn->setStyleSheet("background-color: #4CAF50; color: white; padding: 5px;");
        cancelBtn->setStyleSheet("background-color: #f44336; color: white; padding: 5px;");
        buttonLayout->addWidget(registerBtn);
        buttonLayout->addWidget(cancelBtn);
        formLayout->addRow(buttonLayout);

        connect(registerBtn, &QPushButton::clicked, this, &VoterRegistrationDialog::accept);
        connect(cancelBtn, &QPushButton::clicked, this, &VoterRegistrationDialog::reject);
    }

    int getVoterID() const { return voterIDEdit->text().toInt(); }
    QString getName() const { return nameEdit->text(); }
    QString getCnic() const { return cnicEdit->text(); }
    QString getPassword() const { return passwordEdit->text(); }
    int getPollingStationID() const { return pollingStationCombo->currentData().toInt(); }
    bool isPollingStationSelected() const { return pollingStationCombo->currentIndex() != -1; }

private:
    QLineEdit* voterIDEdit;
    QLineEdit* nameEdit;
    QLineEdit* cnicEdit;
    QLineEdit* passwordEdit;
    QComboBox* pollingStationCombo;
    Node* stationList;
};

// Custom Dialog for Candidate Registration
class CandidateRegistrationDialog : public QDialog {
    Q_OBJECT
public:
    CandidateRegistrationDialog(QWidget* parent = nullptr, Node* stationList = nullptr) : QDialog(parent), stationList(stationList) {
        setWindowTitle("Register Candidate");
        QFormLayout* formLayout = new QFormLayout(this);

        candidateIDEdit = new QLineEdit(this);
        candidateIDEdit->setValidator(new QIntValidator(1, 999999, this));
        nameEdit = new QLineEdit(this);
        partyEdit = new QLineEdit(this);
        stationCheckList = new QListWidget(this);
        stationCheckList->setSelectionMode(QAbstractItemView::MultiSelection);

        Node* current = stationList;
        while (current) {
            if (current->type == Node::POLLING_STATION) {
                QListWidgetItem* item = new QListWidgetItem(QString("%1: %2").arg(current->pollingStation->stationID).arg(QString::fromStdString(current->pollingStation->name)));
                item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
                item->setCheckState(Qt::Unchecked);
                stationCheckList->addItem(item);
            }
            current = current->next;
        }

        formLayout->addRow("Candidate ID:", candidateIDEdit);
        formLayout->addRow("Name:", nameEdit);
        formLayout->addRow("Party:", partyEdit);
        formLayout->addRow("Polling Stations (max 5):", stationCheckList);

        QHBoxLayout* buttonLayout = new QHBoxLayout();
        QPushButton* registerBtn = new QPushButton("Register", this);
        QPushButton* cancelBtn = new QPushButton("Cancel", this);
        registerBtn->setStyleSheet("background-color: #4CAF50; color: white; padding: 5px;");
        cancelBtn->setStyleSheet("background-color: #f44336; color: white; padding: 5px;");
        buttonLayout->addWidget(registerBtn);
        buttonLayout->addWidget(cancelBtn);
        formLayout->addRow(buttonLayout);

        connect(registerBtn, &QPushButton::clicked, this, &CandidateRegistrationDialog::accept);
        connect(cancelBtn, &QPushButton::clicked, this, &CandidateRegistrationDialog::reject);
    }

    int getCandidateID() const { return candidateIDEdit->text().toInt(); }
    QString getName() const { return nameEdit->text(); }
    QString getParty() const { return partyEdit->text(); }
    QVector<int> getSelectedStationIDs() const {
        QVector<int> ids;
        QSet<int> uniqueIds;
        for (int i = 0; i < stationCheckList->count(); ++i) {
            QListWidgetItem* item = stationCheckList->item(i);
            if (item->checkState() == Qt::Checked) {
                QString text = item->text();
                int id = text.split(":")[0].trimmed().toInt();
                if (!uniqueIds.contains(id)) {
                    uniqueIds.insert(id);
                    ids.append(id);
                }
            }
        }
        return ids;
    }

private:
    QLineEdit* candidateIDEdit;
    QLineEdit* nameEdit;
    QLineEdit* partyEdit;
    QListWidget* stationCheckList;
    Node* stationList;
};

// Custom Dialog for Polling Station Registration
class RegisterPollingStationDialog : public QDialog {
    Q_OBJECT
public:
    RegisterPollingStationDialog(QWidget* parent = nullptr) : QDialog(parent) {
        setWindowTitle("Register Polling Station");
        QFormLayout* formLayout = new QFormLayout(this);

        stationIDEdit = new QLineEdit(this);
        stationIDEdit->setValidator(new QIntValidator(1, 999999, this));
        nameEdit = new QLineEdit(this);
        locationEdit = new QLineEdit(this);

        formLayout->addRow("Station ID:", stationIDEdit);
        formLayout->addRow("Name:", nameEdit);
        formLayout->addRow("Location:", locationEdit);

        QHBoxLayout* buttonLayout = new QHBoxLayout();
        QPushButton* registerBtn = new QPushButton("Register", this);
        QPushButton* cancelBtn = new QPushButton("Cancel", this);
        registerBtn->setStyleSheet("background-color: #4CAF50; color: white; padding: 5px;");
        cancelBtn->setStyleSheet("background-color: #f44336; color: white; padding: 5px;");
        buttonLayout->addWidget(registerBtn);
        buttonLayout->addWidget(cancelBtn);
        formLayout->addRow(buttonLayout);

        connect(registerBtn, &QPushButton::clicked, this, &RegisterPollingStationDialog::accept);
        connect(cancelBtn, &QPushButton::clicked, this, &RegisterPollingStationDialog::reject);
    }

    int getStationID() const { return stationIDEdit->text().toInt(); }
    QString getName() const { return nameEdit->text(); }
    QString getLocation() const { return locationEdit->text(); }

private:
    QLineEdit* stationIDEdit;
    QLineEdit* nameEdit;
    QLineEdit* locationEdit;
};

// Custom Dialog for Authenticate Voter
class AuthenticateVoterDialog : public QDialog {
    Q_OBJECT
public:
    AuthenticateVoterDialog(QWidget* parent = nullptr) : QDialog(parent) {
        setWindowTitle("Authenticate Voter");
        QFormLayout* formLayout = new QFormLayout(this);

        voterIDEdit = new QLineEdit(this);
        passwordEdit = new QLineEdit(this);
        passwordEdit->setEchoMode(QLineEdit::Password);

        formLayout->addRow("Voter ID:", voterIDEdit);
        formLayout->addRow("Password:", passwordEdit);

        QHBoxLayout* buttonLayout = new QHBoxLayout();
        QPushButton* authenticateBtn = new QPushButton("Authenticate", this);
        QPushButton* cancelBtn = new QPushButton("Cancel", this);
        authenticateBtn->setStyleSheet("background-color: #4CAF50; color: white; padding: 5px;");
        cancelBtn->setStyleSheet("background-color: #f44336; color: white; padding: 5px;");
        buttonLayout->addWidget(authenticateBtn);
        buttonLayout->addWidget(cancelBtn);
        formLayout->addRow(buttonLayout);

        connect(authenticateBtn, &QPushButton::clicked, this, &AuthenticateVoterDialog::accept);
        connect(cancelBtn, &QPushButton::clicked, this, &AuthenticateVoterDialog::reject);
    }

    int getVoterID() const { return voterIDEdit->text().toInt(); }
    QString getPassword() const { return passwordEdit->text(); }

private:
    QLineEdit* voterIDEdit;
    QLineEdit* passwordEdit;
};

// Custom Dialog for Cast Vote
class CastVoteDialog : public QDialog {
    Q_OBJECT
public:
    CastVoteDialog(Node* candidateList, int voterStationID, multimap<int, int>& mapRef, QWidget* parent = nullptr)
        : QDialog(parent), voterStationID(voterStationID), candidateStationMap(mapRef) {
        setWindowTitle("Cast Vote");
        QFormLayout* formLayout = new QFormLayout(this);

        candidateComboBox = new QComboBox(this);
        Node* current = candidateList;
        while (current) {
            if (current->type == Node::CANDIDATE) {
                bool eligible = false;
                auto range = candidateStationMap.equal_range(current->candidate->candidateID);
                for (auto it = range.first; it != range.second; ++it) {
                    if (it->second == voterStationID) {
                        eligible = true;
                        break;
                    }
                }
                if (eligible) {
                    candidateComboBox->addItem(QString("ID: %1, Name: %2, Party: %3").arg(current->candidate->candidateID).arg(QString::fromStdString(current->candidate->name)).arg(QString::fromStdString(current->candidate->party)), current->candidate->candidateID);
                }
            }
            current = current->next;
        }
        candidateComboBox->setStyleSheet("padding: 5px; background-color: #424242; color: #ffffff; border: 1px solid #616161;");

        formLayout->addRow("Select Candidate:", candidateComboBox);

        QHBoxLayout* buttonLayout = new QHBoxLayout();
        QPushButton* voteBtn = new QPushButton("Vote", this);
        QPushButton* cancelBtn = new QPushButton("Cancel", this);
        voteBtn->setStyleSheet("background-color: #4CAF50; color: white; padding: 5px;");
        cancelBtn->setStyleSheet("background-color: #f44336; color: white; padding: 5px;");
        buttonLayout->addWidget(voteBtn);
        buttonLayout->addWidget(cancelBtn);
        formLayout->addRow(buttonLayout);

        connect(voteBtn, &QPushButton::clicked, this, &CastVoteDialog::accept);
        connect(cancelBtn, &QPushButton::clicked, this, &CastVoteDialog::reject);
    }

    int getSelectedCandidateID() const { return candidateComboBox->currentData().toInt(); }

private:
    QComboBox* candidateComboBox;
    int voterStationID;
    multimap<int, int>& candidateStationMap;
};

class DigitalVotingSystem : public QMainWindow {
    Q_OBJECT
private:
    Node* voterList = nullptr;
    Node* candidateList = nullptr;
    Node* pollingStationList = nullptr;
    stack<Voter> voteStack;
    queue<Voter> voteQueue;
    unordered_map<int, string> voterAuth;
    multimap<int, int> candidateStationMap; // Maps candidateID to pollingStationID
    map<int, int> stationVoteMap; // Maps pollingStationID to vote count
    int currentVoterID = -1;
    bool isAuthenticated = false;
    QTextEdit* output;
    QTableWidget* resultsTable;

    bool isVoterIDUnique(int id) {
        Node* current = voterList;
        while (current) {
            if (current->type == Node::VOTER && current->voter->voterID == id) return false;
            current = current->next;
        }
        return true;
    }

    bool isCnicValid(const string& cnic) {
        return cnic.length() == 13 && all_of(cnic.begin(), cnic.end(), ::isdigit);
    }

    bool isCandidateIDUnique(int id) {
        Node* current = candidateList;
        while (current) {
            if (current->type == Node::CANDIDATE && current->candidate->candidateID == id) return false;
            current = current->next;
        }
        return true;
    }

    bool isStationIDUnique(int id) {
        Node* current = pollingStationList;
        while (current) {
            if (current->type == Node::POLLING_STATION && current->pollingStation->stationID == id) return false;
            current = current->next;
        }
        return true;
    }

public:
    DigitalVotingSystem(QWidget* parent = nullptr) : QMainWindow(parent) {
        setWindowTitle("Digital Voting System");
        resize(900, 600);
        setStyleSheet("background-color: #2d2d2d; color: #ffffff;");

        QWidget* central = new QWidget(this);
        setCentralWidget(central);
        QVBoxLayout* mainLayout = new QVBoxLayout(central);

        // Title
        QLabel* titleLabel = new QLabel("Digital Voting System", this);
        titleLabel->setAlignment(Qt::AlignCenter);
        titleLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: #ffffff; margin: 10px;");
        mainLayout->addWidget(titleLabel);

        // Toolbar Section
        QHBoxLayout* toolbarLayout = new QHBoxLayout();
        QPushButton* registerVoterBtn = new QPushButton("Register Voter", this);
        QPushButton* registerCandidateBtn = new QPushButton("Register Candidate", this);
        QPushButton* registerStationBtn = new QPushButton("Register Polling Station", this);
        QPushButton* authenticateBtn = new QPushButton("Authenticate Voter", this);
        QPushButton* castVoteBtn = new QPushButton("Cast Vote", this);
        QPushButton* undoVoteBtn = new QPushButton("Undo Vote", this);
        QPushButton* processQueueBtn = new QPushButton("Process Vote Queue", this);
        QPushButton* showResultsBtn = new QPushButton("Show Results", this);
        QPushButton* showStationResultsBtn = new QPushButton("Show Station Results", this);

        QString buttonStyle = "QPushButton { background-color: #2196F3; color: white; padding: 8px; margin: 5px; border-radius: 5px; }"
                              "QPushButton:hover { background-color: #1976D2; }";
        registerVoterBtn->setStyleSheet(buttonStyle);
        registerCandidateBtn->setStyleSheet(buttonStyle);
        registerStationBtn->setStyleSheet(buttonStyle);
        authenticateBtn->setStyleSheet(buttonStyle);
        castVoteBtn->setStyleSheet(buttonStyle);
        undoVoteBtn->setStyleSheet(buttonStyle);
        processQueueBtn->setStyleSheet(buttonStyle);
        showResultsBtn->setStyleSheet(buttonStyle);
        showStationResultsBtn->setStyleSheet(buttonStyle);

        toolbarLayout->addWidget(registerVoterBtn);
        toolbarLayout->addWidget(registerCandidateBtn);
        toolbarLayout->addWidget(registerStationBtn);
        toolbarLayout->addWidget(authenticateBtn);
        toolbarLayout->addWidget(castVoteBtn);
        toolbarLayout->addWidget(undoVoteBtn);
        toolbarLayout->addWidget(processQueueBtn);
        toolbarLayout->addWidget(showResultsBtn);
        toolbarLayout->addWidget(showStationResultsBtn);
        mainLayout->addLayout(toolbarLayout);

        // Output Area
        output = new QTextEdit(this);
        output->setReadOnly(true);
        output->setText("Welcome to the Digital Voting System");
        output->setStyleSheet("background-color: #424242; color: #ffffff; border: 1px solid #616161; padding: 5px; font-size: 14px;");
        mainLayout->addWidget(output);

        // Results Table
        resultsTable = new QTableWidget(this);
        resultsTable->setColumnCount(5);
        resultsTable->setHorizontalHeaderLabels({"Candidate ID", "Name", "Party", "Votes", "Polling Station"});
        resultsTable->setStyleSheet("background-color: #424242; color: #ffffff; border: 1px solid #616161; alternate-background-color: #383838;");
        resultsTable->setAlternatingRowColors(true);
        resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        resultsTable->resizeColumnsToContents();
        mainLayout->addWidget(resultsTable);

        connect(registerVoterBtn, &QPushButton::clicked, this, &DigitalVotingSystem::onRegisterVoter);
        connect(registerCandidateBtn, &QPushButton::clicked, this, &DigitalVotingSystem::onRegisterCandidate);
        connect(registerStationBtn, &QPushButton::clicked, this, &DigitalVotingSystem::onRegisterPollingStation);
        connect(authenticateBtn, &QPushButton::clicked, this, &DigitalVotingSystem::onAuthenticateVoter);
        connect(castVoteBtn, &QPushButton::clicked, this, &DigitalVotingSystem::onCastVote);
        connect(undoVoteBtn, &QPushButton::clicked, this, &DigitalVotingSystem::onUndoVote);
        connect(processQueueBtn, &QPushButton::clicked, this, &DigitalVotingSystem::onProcessQueue);
        connect(showResultsBtn, &QPushButton::clicked, this, &DigitalVotingSystem::onShowResults);
        connect(showStationResultsBtn, &QPushButton::clicked, this, &DigitalVotingSystem::onShowStationResults);
    }

    ~DigitalVotingSystem() {
        Node* current = voterList;
        while (current) {
            Node* next = current->next;
            delete current;
            current = next;
        }
        current = candidateList;
        while (current) {
            Node* next = current->next;
            delete current;
            current = next;
        }
        current = pollingStationList;
        while (current) {
            Node* next = current->next;
            delete current;
            current = next;
        }
    }

private slots:
    void onRegisterVoter() {
        if (!pollingStationList) {
            QMessageBox::warning(this, "Error", "No polling stations registered. Please register a polling station first.");
            return;
        }
        VoterRegistrationDialog dialog(this, pollingStationList);
        if (dialog.exec() == QDialog::Accepted) {
            int id = dialog.getVoterID();
            QString name = dialog.getName();
            QString cnic = dialog.getCnic();
            QString password = dialog.getPassword();
            int stationID = dialog.getPollingStationID();

            if (id <= 0) {
                QMessageBox::warning(this, "Error", "Invalid Voter ID. Please enter a positive number.");
                return;
            }
            if (name.isEmpty()) {
                QMessageBox::warning(this, "Error", "Name cannot be empty.");
                return;
            }
            if (cnic.isEmpty() || !isCnicValid(cnic.toStdString())) {
                QMessageBox::warning(this, "Error", "CNIC must be 13 digits.");
                return;
            }
            if (password.isEmpty()) {
                QMessageBox::warning(this, "Error", "Password cannot be empty.");
                return;
            }
            if (stationID <= 0 || !dialog.isPollingStationSelected()) {
                QMessageBox::warning(this, "Error", "Please select a valid polling station.");
                return;
            }
            if (!isVoterIDUnique(id)) {
                QMessageBox::warning(this, "Error", "Voter ID already exists");
                return;
            }

            Voter* voter = new Voter{id, name.toStdString(), cnic.toStdString(), password.toStdString(), false, -1, stationID};
            Node* newNode = new Node(voter);
            newNode->next = voterList;
            voterList = newNode;
            voterAuth[id] = password.toStdString();
            output->append("Voter registered successfully at Station " + QString::number(stationID));
        }
    }

    void onRegisterCandidate() {
        if (!pollingStationList) {
            QMessageBox::warning(this, "Error", "No polling stations registered. Please register a polling station first.");
            return;
        }
        CandidateRegistrationDialog dialog(this, pollingStationList);
        if (dialog.exec() == QDialog::Accepted) {
            int id = dialog.getCandidateID();
            QString name = dialog.getName();
            QString party = dialog.getParty();
            QVector<int> stationIDs = dialog.getSelectedStationIDs();

            if (id <= 0) {
                QMessageBox::warning(this, "Error", "Invalid Candidate ID. Please enter a positive number.");
                return;
            }
            if (name.isEmpty()) {
                QMessageBox::warning(this, "Error", "Name cannot be empty.");
                return;
            }
            if (party.isEmpty()) {
                QMessageBox::warning(this, "Error", "Party cannot be empty.");
                return;
            }
            if (stationIDs.isEmpty()) {
                QMessageBox::warning(this, "Error", "Please select at least one polling station.");
                return;
            }
            if (stationIDs.size() > 5) {
                QMessageBox::warning(this, "Error", "Maximum 5 polling stations allowed.");
                return;
            }
            if (!isCandidateIDUnique(id)) {
                QMessageBox::warning(this, "Error", "Candidate ID already exists");
                return;
            }

            Candidate* candidate = new Candidate{id, name.toStdString(), party.toStdString(), 0};
            Node* newNode = new Node(candidate);
            newNode->next = candidateList;
            candidateList = newNode;
            for (int stationID : stationIDs) {
                Node* current = pollingStationList;
                bool stationExists = false;
                while (current) {
                    if (current->type == Node::POLLING_STATION && current->pollingStation->stationID == stationID) {
                        stationExists = true;
                        break;
                    }
                    current = current->next;
                }
                if (stationExists) {
                    candidateStationMap.insert({id, stationID});
                }
            }
            QStringList idStrings;
            for (int id : stationIDs) idStrings << QString::number(id);
            output->append("Candidate registered successfully for stations: " + idStrings.join(", "));
        }
    }

    void onRegisterPollingStation() {
        RegisterPollingStationDialog dialog(this);
        if (dialog.exec() == QDialog::Accepted) {
            int id = dialog.getStationID();
            QString name = dialog.getName();
            QString location = dialog.getLocation();

            if (id <= 0) {
                QMessageBox::warning(this, "Error", "Invalid Station ID. Please enter a positive number.");
                return;
            }
            if (name.isEmpty()) {
                QMessageBox::warning(this, "Error", "Name cannot be empty.");
                return;
            }
            if (location.isEmpty()) {
                QMessageBox::warning(this, "Error", "Location cannot be empty.");
                return;
            }
            if (!isStationIDUnique(id)) {
                QMessageBox::warning(this, "Error", "Station ID already exists");
                return;
            }

            PollingStation* ps = new PollingStation(id, name.toStdString(), location.toStdString());
            Node* newNode = new Node(ps);
            newNode->next = pollingStationList;
            pollingStationList = newNode;
            output->append("Polling Station registered successfully: ID " + QString::number(id) + ", " + name);
        }
    }

    void onAuthenticateVoter() {
        AuthenticateVoterDialog dialog(this);
        if (dialog.exec() == QDialog::Accepted) {
            int id = dialog.getVoterID();
            QString password = dialog.getPassword();

            if (voterAuth.find(id) != voterAuth.end() && voterAuth[id] == password.toStdString()) {
                Node* current = voterList;
                while (current) {
                    if (current->type == Node::VOTER && current->voter->voterID == id) {
                        if (!current->voter->voteCasted) {
                            currentVoterID = id;
                            isAuthenticated = true;
                            output->append("Authentication successful for Voter ID " + QString::number(id));
                            return;
                        } else {
                            output->append("Authentication failed: Already voted");
                            return;
                        }
                    }
                    current = current->next;
                }
                output->append("Authentication failed: Voter not found");
            } else {
                output->append("Authentication failed: Invalid credentials");
            }
        }
    }

    void onCastVote() {
        if (!isAuthenticated) {
            QMessageBox::warning(this, "Error", "Please authenticate first");
            return;
        }
        Node* voterNode = voterList;
        while (voterNode && (voterNode->type != Node::VOTER || voterNode->voter->voterID != currentVoterID)) {
            voterNode = voterNode->next;
        }
        if (!voterNode) {
            QMessageBox::warning(this, "Error", "Voter not found");
            isAuthenticated = false;
            return;
        }
        if (voterNode->voter->voteCasted) {
            QMessageBox::warning(this, "Error", "Voter has already voted and cannot vote again");
            isAuthenticated = false;
            return;
        }
        int voterStationID = voterNode->voter->pollingStationID;

        CastVoteDialog dialog(candidateList, voterStationID, candidateStationMap, this);
        if (dialog.exec() == QDialog::Accepted) {
            int candidateID = dialog.getSelectedCandidateID();
            output->append(QString("Selected Candidate ID: %1").arg(candidateID));
            Node* candidateNode = candidateList;
            while (candidateNode && (candidateNode->type != Node::CANDIDATE || candidateNode->candidate->candidateID != candidateID)) {
                candidateNode = candidateNode->next;
            }
            if (!candidateNode) {
                QMessageBox::warning(this, "Error", "Invalid Candidate ID");
                isAuthenticated = false;
                return;
            }

            QString candidateInfo = QString("Candidate: %1 (Party: %2)")
                                        .arg(QString::fromStdString(candidateNode->candidate->name))
                                        .arg(QString::fromStdString(candidateNode->candidate->party));
            QMessageBox::StandardButton reply = QMessageBox::question(
                this, "Confirm Vote", "Are you sure you want to vote for " + candidateInfo + "?",
                QMessageBox::Yes | QMessageBox::No
                );
            if (reply != QMessageBox::Yes) {
                output->append("Vote cancelled");
                isAuthenticated = false;
                return;
            }

            voterNode->voter->voteCasted = true;
            voterNode->voter->candidateID = candidateID;
            voteQueue.push(*voterNode->voter);
            voteStack.push(*voterNode->voter);
            candidateNode->candidate->voteCount++;
            stationVoteMap[voterStationID]++;
            output->append("Vote casted successfully for " + candidateInfo + " at Station " + QString::number(voterStationID));
            isAuthenticated = false; // Reset authentication after voting
        }
    }
    void onUndoVote() {
        if (voteStack.empty()) {
            QMessageBox::warning(this, "Error", "No votes to undo");
            return;
        }
        Voter lastVote = voteStack.top();
        if (isAuthenticated && currentVoterID != -1 && currentVoterID != lastVote.voterID) {
            QMessageBox::warning(this, "Error", "Cannot undo another voter's vote after authentication");
            return;
        }
        voteStack.pop();
        Node* voterNode = voterList;
        while (voterNode && (voterNode->type != Node::VOTER || voterNode->voter->voterID != lastVote.voterID)) {
            voterNode = voterNode->next;
        }
        if (voterNode) {
            voterNode->voter->voteCasted = false;
            voterNode->voter->candidateID = -1;
            Node* candidateNode = candidateList;
            while (candidateNode && (candidateNode->type != Node::CANDIDATE || candidateNode->candidate->candidateID != lastVote.candidateID)) {
                candidateNode = candidateNode->next;
            }
            if (candidateNode) {
                candidateNode->candidate->voteCount--;
                stationVoteMap[lastVote.pollingStationID]--;
            }
        }
        output->append("Vote undone successfully");
        if (isAuthenticated) isAuthenticated = false; // Reset only if authenticated
    }

    void onProcessQueue() {
        QString result;
        while (!voteQueue.empty()) {
            Voter voter = voteQueue.front();
            voteQueue.pop();
            result += QString("Processed vote for Voter ID: %1 at Station %2\n").arg(voter.voterID).arg(voter.pollingStationID);
            Node* candidateNode = candidateList;
            while (candidateNode && (candidateNode->type != Node::CANDIDATE || candidateNode->candidate->candidateID != voter.candidateID)) {
                candidateNode = candidateNode->next;
            }
            if (candidateNode) {
                candidateNode->candidate->voteCount++;
                stationVoteMap[voter.pollingStationID]++;
            }
        }
        if (!result.isEmpty()) {
            output->append(result);
        } else {
            output->append("No votes in queue");
        }
    }

    void onShowResults() {
        unordered_map<int, int> candidateVotes;
        unordered_map<int, map<int, int>> stationCandidateVotes;

        Node* current = voterList;
        while (current) {
            if (current->type == Node::VOTER && current->voter->voteCasted && current->voter->candidateID != -1) {
                int candidateID = current->voter->candidateID;
                int stationID = current->voter->pollingStationID;
                candidateVotes[candidateID]++;
                stationCandidateVotes[candidateID][stationID]++;
            }
            current = current->next;
        }

        vector<pair<int, pair<int, Candidate*>>> sortedCandidates;
        current = candidateList;
        while (current) {
            if (current->type == Node::CANDIDATE) {
                Candidate* c = current->candidate;
                int totalVotes = candidateVotes[c->candidateID];
                if (totalVotes > 0) {
                    sortedCandidates.push_back({totalVotes, {c->candidateID, c}});
                }
            }
            current = current->next;
        }
        sort(sortedCandidates.begin(), sortedCandidates.end(), [](const pair<int, pair<int, Candidate*>>& a, const pair<int, pair<int, Candidate*>>& b) {
            return a.first > b.first;
        });

        resultsTable->setRowCount(sortedCandidates.size());
        for (size_t i = 0; i < sortedCandidates.size(); ++i) {
            const auto& entry = sortedCandidates[i];
            int candidateID = entry.second.first;
            Candidate* c = entry.second.second;
            resultsTable->setItem(i, 0, new QTableWidgetItem(QString::number(candidateID)));
            resultsTable->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(c->name)));
            resultsTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(c->party)));
            resultsTable->setItem(i, 3, new QTableWidgetItem(QString::number(entry.first)));
            int maxStationVotes = 0;
            int representativeStation = -1;
            for (const auto& stationPair : stationCandidateVotes[candidateID]) {
                if (stationPair.second > maxStationVotes) {
                    maxStationVotes = stationPair.second;
                    representativeStation = stationPair.first;
                }
            }
            resultsTable->setItem(i, 4, new QTableWidgetItem(representativeStation != -1 ? QString::number(representativeStation) : ""));
        }
        resultsTable->resizeColumnsToContents();

        QString result = "Election Results (Combined):\n";
        if (sortedCandidates.empty()) {
            output->append("No candidates registered or no votes cast");
            return;
        }
        output->append(result);
    }

    void onShowStationResults() {
        QDialog dialog(this);
        dialog.setWindowTitle("Station Results");
        QVBoxLayout* layout = new QVBoxLayout(&dialog);

        Node* current = pollingStationList;
        while (current) {
            if (current->type == Node::POLLING_STATION) {
                PollingStation* ps = current->pollingStation;
                QTableWidget* table = new QTableWidget(0, 4, &dialog);
                table->setHorizontalHeaderLabels({"Candidate ID", "Name", "Party", "Votes"});
                table->setStyleSheet("background-color: #424242; color: #ffffff; border: 1px solid #616161; alternate-background-color: #383838;");
                table->setAlternatingRowColors(true);
                table->setEditTriggers(QAbstractItemView::NoEditTriggers);

                unordered_map<int, int> stationVotes;
                Node* voter = voterList;
                while (voter) {
                    if (voter->type == Node::VOTER && voter->voter->voteCasted && voter->voter->pollingStationID == ps->stationID && voter->voter->candidateID != -1) {
                        stationVotes[voter->voter->candidateID]++;
                    }
                    voter = voter->next;
                }

                vector<pair<int, Candidate*>> stationCandidates;
                Node* cand = candidateList;
                while (cand) {
                    if (cand->type == Node::CANDIDATE) {
                        Candidate* c = cand->candidate;
                        int votes = stationVotes[c->candidateID];
                        if (votes > 0) {
                            stationCandidates.push_back({votes, c});
                        }
                    }
                    cand = cand->next;
                }
                sort(stationCandidates.begin(), stationCandidates.end(), [](const pair<int, Candidate*>& a, const pair<int, Candidate*>& b) {
                    return a.first > b.first;
                });

                table->setRowCount(stationCandidates.size());
                for (size_t i = 0; i < stationCandidates.size(); ++i) {
                    const auto& pair = stationCandidates[i];
                    table->setItem(i, 0, new QTableWidgetItem(QString::number(pair.second->candidateID)));
                    table->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(pair.second->name)));
                    table->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(pair.second->party)));
                    table->setItem(i, 3, new QTableWidgetItem(QString::number(pair.first)));
                }
                table->resizeColumnsToContents();
                layout->addWidget(new QLabel(QString("Station %1: %2").arg(ps->stationID).arg(QString::fromStdString(ps->name))));
                layout->addWidget(table);
            }
            current = current->next;
        }

        QPushButton* closeBtn = new QPushButton("Close", &dialog);
        closeBtn->setStyleSheet("background-color: #f44336; color: white; padding: 5px;");
        layout->addWidget(closeBtn);
        connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
        dialog.exec();
    }
};

#include "main.moc"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    DigitalVotingSystem window;
    window.show();
    return app.exec();
}
