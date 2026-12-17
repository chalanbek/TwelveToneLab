#include "MidiPanel.h"
#include "MidiViewer/MidiReader.h"
#include "MidiViewer/MidiSelection.h"
#include "MidiViewer/MidiTime.h"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMimeData>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>

namespace {
constexpr int kSpacing     = 8;
constexpr int kTimeWidth   = 110;
constexpr int kButtonSize  = 28;

constexpr const char *kPanelStyle = R"QSS(
QLabel#midiName { font-size: 12pt; font-weight: 600; }
QLabel#midiMuted { color: #8b93a1; }
QLabel#midiError { color: #ff7b7b; }
QListWidget, QLineEdit {
    background-color: #14161b;
    color: #e6e8ec;
    border: 1px solid #2a2e38;
    border-radius: 8px;
    padding: 6px 8px;
}
QLineEdit:focus { border: 1px solid #6c8cff; }
QListWidget::item { padding: 3px 0; }
QListWidget::item:disabled { color: #5b6270; }
QListWidget::indicator {
    width: 16px;
    height: 16px;
    border: 1px solid #5b6270;
    border-radius: 4px;
    background-color: #14161b;
}
QListWidget::indicator:checked { background-color: #6c8cff; border: 1px solid #6c8cff; }
QToolButton { background: transparent; color: #e6e8ec; border: none; font-weight: 600; }
QPushButton[secondary="true"] { border: 1px solid #2a2e38; padding: 6px 12px; }
QPushButton[primary="true"] { background-color: #6c8cff; color: #0f1115; font-weight: 600; }
QPushButton[primary="true"]:hover { background-color: #839eff; }
QPushButton[primary="true"]:disabled { background-color: #2a2e38; color: #5b6270; }
)QSS";

QString decodeName(const std::string &raw){
    const QByteArray bytes = QByteArray::fromStdString(raw);
    const QString utf8 = QString::fromUtf8(bytes);
    if(!utf8.contains(QChar::ReplacementCharacter)) return utf8.trimmed();

    QString result;
    for(const char c : bytes){
        const auto code = static_cast<unsigned char>(c);
        if(code >= 0xC0) result += QChar(0x0410 + code - 0xC0);
        else if(code == 0xA8) result += QChar(0x0401);
        else if(code == 0xB8) result += QChar(0x0451);
        else result += QChar(code);
    }
    return result.trimmed();
}

QPushButton *makeButton(const QString &text, const char *role, QWidget *parent){
    auto *button = new QPushButton(text, parent);
    button->setProperty(role, true);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QLabel *makeLabel(const QString &text, const char *name, QWidget *parent){
    auto *label = new QLabel(text, parent);
    label->setObjectName(QLatin1String(name));
    label->setWordWrap(true);
    return label;
}
}

MidiPanel::MidiPanel(QWidget *parent)
    : QWidget(parent)
{
    setStyleSheet(QString::fromLatin1(kPanelStyle));
    setAcceptDrops(true);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    m_emptyPage = buildEmptyPage();
    m_songPage = buildSongPage();
    root->addWidget(m_emptyPage);
    root->addWidget(m_songPage);
    m_songPage->hide();
}

QWidget *MidiPanel::buildEmptyPage(){
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->addStretch();
    auto *hint = makeLabel(tr("Перетащите MIDI сюда\nили Файл → Импорт → MIDI…"), "midiMuted", page);
    hint->setAlignment(Qt::AlignCenter);
    m_emptyError = makeLabel(QString(), "midiError", page);
    m_emptyError->setAlignment(Qt::AlignCenter);
    layout->addWidget(hint);
    layout->addWidget(m_emptyError);
    layout->addStretch();
    return page;
}

QWidget *MidiPanel::buildSongPage(){
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(kSpacing);

    auto *header = new QHBoxLayout;
    m_nameLabel = makeLabel(QString(), "midiName", page);
    m_nameLabel->setWordWrap(false);
    m_nameLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_durationLabel = makeLabel(QString(), "midiMuted", page);
    m_durationLabel->setWordWrap(false);
    auto *closeButton = makeButton(QStringLiteral("✕"), "secondary", page);
    closeButton->setToolTip(tr("Закрыть MIDI"));
    closeButton->setFixedSize(kButtonSize, kButtonSize);
    closeButton->setStyleSheet(QStringLiteral("padding: 0px;"));
    header->addWidget(m_nameLabel, 1);
    header->addWidget(m_durationLabel);
    header->addWidget(closeButton);
    layout->addLayout(header);

    m_tracksToggle = new QToolButton(page);
    m_tracksToggle->setCheckable(true);
    m_tracksToggle->setChecked(true);
    m_tracksToggle->setArrowType(Qt::DownArrow);
    m_tracksToggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_tracksToggle->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_tracksToggle, 0, Qt::AlignLeft);

    m_tracksBox = new QWidget(page);
    auto *tracksLayout = new QVBoxLayout(m_tracksBox);
    tracksLayout->setContentsMargins(0, 0, 0, 0);
    tracksLayout->setSpacing(kSpacing);
    m_trackList = new QListWidget(m_tracksBox);
    m_trackList->setSelectionMode(QAbstractItemView::NoSelection);
    tracksLayout->addWidget(m_trackList, 1);
    auto *trackButtons = new QHBoxLayout;
    auto *allButton = makeButton(tr("выбрать все"), "secondary", m_tracksBox);
    auto *noneButton = makeButton(tr("снять все"), "secondary", m_tracksBox);
    trackButtons->addWidget(allButton);
    trackButtons->addWidget(noneButton);
    trackButtons->addStretch();
    tracksLayout->addLayout(trackButtons);
    layout->addWidget(m_tracksBox, 1);

    auto *range = new QHBoxLayout;
    m_fromEdit = new QLineEdit(page);
    m_toEdit = new QLineEdit(page);
    for(QLineEdit *edit : {m_fromEdit, m_toEdit}){
        edit->setFixedWidth(kTimeWidth);
        edit->setToolTip(tr("Секунды или минуты:секунды, например 1:05.250"));
    }
    auto *wholeButton = makeButton(tr("весь файл"), "secondary", page);
    range->addWidget(new QLabel(tr("Начало:"), page));
    range->addWidget(m_fromEdit);
    range->addWidget(new QLabel(tr("Конец:"), page));
    range->addWidget(m_toEdit);
    range->addWidget(wholeButton);
    range->addStretch();
    layout->addLayout(range);

    m_errorLabel = makeLabel(QString(), "midiError", page);
    m_errorLabel->hide();
    layout->addWidget(m_errorLabel);
    m_previewLabel = makeLabel(QString(), "midiMuted", page);
    layout->addWidget(m_previewLabel);
    m_fillButton = makeButton(tr("заполнить сет"), "primary", page);
    layout->addWidget(m_fillButton, 0, Qt::AlignLeft);
    layout->addStretch();

    connect(closeButton, &QPushButton::clicked, this, &MidiPanel::closeRequested);
    connect(m_tracksToggle, &QToolButton::toggled, this, [this](bool open){
        m_tracksToggle->setArrowType(open ? Qt::DownArrow : Qt::RightArrow);
        m_tracksBox->setVisible(open);
    });
    connect(m_trackList, &QListWidget::itemChanged, this, [this]{ commitTracks(); });
    connect(allButton, &QPushButton::clicked, this, [this]{ checkAll(true); });
    connect(noneButton, &QPushButton::clicked, this, [this]{ checkAll(false); });
    connect(m_fromEdit, &QLineEdit::editingFinished, this, &MidiPanel::commitRange);
    connect(m_toEdit, &QLineEdit::editingFinished, this, &MidiPanel::commitRange);
    connect(wholeButton, &QPushButton::clicked, this, &MidiPanel::selectWholeFile);
    connect(static_cast<QPushButton *>(m_fillButton), &QPushButton::clicked, this, &MidiPanel::fill);
    return page;
}

bool MidiPanel::canOpen(const QString &path){
    return MidiReader::load(path.toStdString()).has_value();
}

void MidiPanel::setState(const MidiState &state){
    const bool reload = state.path != m_state.path;
    m_state = state;
    if(reload) load();
    if(!m_song) return;

    if(!m_state.configured){
        m_state.tracks.clear();
        for(std::size_t i = 0; i < m_song->tracks.size(); ++i)
            if(!m_song->tracks[i].isDrums()) m_state.tracks.push_back(static_cast<int>(i));
        m_state.from = 0.0;
        m_state.to = m_song->duration;
        m_state.configured = true;
        emit stateEdited(m_state);
    }
    showState();
}

void MidiPanel::load(){
    m_song.reset();
    m_emptyError->clear();
    m_errorLabel->hide();
    if(!m_state.path.empty()){
        m_song = MidiReader::load(m_state.path);
        if(!m_song) showOpenError(QString::fromStdString(m_state.path));
    }
    m_emptyPage->setVisible(!m_song);
    m_songPage->setVisible(m_song.has_value());
    if(!m_song) return;

    const QString name = QFileInfo(QString::fromStdString(m_state.path)).fileName();
    m_nameLabel->setText(name);
    m_nameLabel->setToolTip(name);
    m_durationLabel->setText(QString::fromStdString(MidiTime::format(m_song->duration)));
    m_tracksToggle->setChecked(true);
    fillTracks();
}

void MidiPanel::fillTracks(){
    const QSignalBlocker blocker(m_trackList);
    m_trackList->clear();
    for(std::size_t i = 0; i < m_song->tracks.size(); ++i){
        const MidiTrack &track = m_song->tracks[i];
        QString title = decodeName(track.name);
        if(title.isEmpty()) title = tr("Дорожка %1").arg(i + 1);
        QString text = tr("%1 — канал %2, нот: %3")
            .arg(title).arg(track.channel + 1).arg(track.notes.size());
        if(track.isDrums()) text += tr(" (ударные, не учитываются)");

        auto *item = new QListWidgetItem(text, m_trackList);
        item->setFlags(track.isDrums() ? Qt::ItemIsUserCheckable
                                       : Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
        item->setCheckState(Qt::Unchecked);
    }
}

void MidiPanel::showState(){
    const QSignalBlocker blocker(m_trackList);
    for(int i = 0; i < m_trackList->count(); ++i){
        const bool on = std::find(m_state.tracks.begin(), m_state.tracks.end(), i) != m_state.tracks.end();
        m_trackList->item(i)->setCheckState(on ? Qt::Checked : Qt::Unchecked);
    }
    m_fromEdit->setText(QString::fromStdString(MidiTime::format(m_state.from)));
    m_toEdit->setText(QString::fromStdString(MidiTime::format(m_state.to)));
    updatePreview();
}

void MidiPanel::commitTracks(){
    m_state.tracks.clear();
    for(int i = 0; i < m_trackList->count(); ++i)
        if(m_trackList->item(i)->checkState() == Qt::Checked) m_state.tracks.push_back(i);
    emit stateEdited(m_state);
    updatePreview();
}

void MidiPanel::commitRange(){
    if(!m_song || (!m_fromEdit->isModified() && !m_toEdit->isModified())) return;

    double from = m_state.from;
    double to = m_state.to;
    bool valid = true;
    auto read = [&](QLineEdit *edit, double &value){
        if(!edit->isModified()) return;
        const auto parsed = MidiTime::parse(edit->text().toStdString());
        if(parsed) value = std::min(*parsed, m_song->duration);
        else valid = false;
    };
    read(m_fromEdit, from);
    read(m_toEdit, to);

    QString error;
    if(!valid) error = tr("Неверный формат времени");
    else if(from >= to) error = tr("Начало должно быть раньше конца");
    if(error.isEmpty()){
        m_state.from = from;
        m_state.to = to;
        emit stateEdited(m_state);
    }
    m_errorLabel->setText(error);
    m_errorLabel->setVisible(!error.isEmpty());
    showState();
}

void MidiPanel::checkAll(bool checked){
    {
        const QSignalBlocker blocker(m_trackList);
        for(int i = 0; i < m_trackList->count(); ++i){
            QListWidgetItem *item = m_trackList->item(i);
            if(item->flags() & Qt::ItemIsEnabled) item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
        }
    }
    commitTracks();
}

void MidiPanel::selectWholeFile(){
    if(!m_song) return;
    m_state.from = 0.0;
    m_state.to = m_song->duration;
    m_errorLabel->hide();
    emit stateEdited(m_state);
    showState();
}

PCPitches MidiPanel::selectedPitches() const{
    if(!m_song) return PCPitches();
    const std::vector<std::size_t> tracks(m_state.tracks.begin(), m_state.tracks.end());
    return MidiSelection::collect(*m_song, tracks, m_state.from, m_state.to);
}

void MidiPanel::updatePreview(){
    int notes = 0;
    for(int index : m_state.tracks){
        if(!m_song || index < 0 || index >= static_cast<int>(m_song->tracks.size())) continue;
        for(const MidiNote &note : m_song->tracks[static_cast<std::size_t>(index)].notes)
            if(MidiSelection::overlaps(note, m_state.from, m_state.to)) ++notes;
    }

    const PCPitches pcs = selectedPitches();
    const int tracks = static_cast<int>(m_state.tracks.size());
    m_tracksToggle->setText(tr("Дорожки (выбрано %1 из %2)").arg(tracks).arg(m_trackList->count()));

    QString text = tr("Нот в промежутке: %1").arg(notes);
    if(pcs.size() > 0){
        QStringList values;
        for(int pc : pcs) values << QString::number(pc);
        text += tr("\nЗвуковысотные классы (%1): %2").arg(pcs.size()).arg(values.join(QLatin1Char(' ')));
        if(!PCCalc::checkSetSize(static_cast<int>(pcs.size())))
            text += tr("\nНомер Форта определён только для наборов из 3–9 классов");
    }
    m_previewLabel->setText(text);
    m_fillButton->setEnabled(pcs.size() > 0);
}

void MidiPanel::fill(){
    const PCPitches pcs = selectedPitches();
    if(pcs.size() > 0) emit fillRequested(PCVector(pcs.begin(), pcs.end()));
}

void MidiPanel::showOpenError(const QString &path){
    const QString text = tr("Не удалось открыть «%1»").arg(QFileInfo(path).fileName());
    QLabel *label = m_song ? m_errorLabel : m_emptyError;
    label->setText(text);
    label->show();
}

QString MidiPanel::droppedPath(const QDropEvent *event) const{
    if(m_song || !event->mimeData()->hasUrls()) return QString();
    const QList<QUrl> urls = event->mimeData()->urls();
    if(urls.size() != 1 || !urls.first().isLocalFile()) return QString();
    const QString path = urls.first().toLocalFile();
    const QString suffix = QFileInfo(path).suffix().toLower();
    if(suffix != QStringLiteral("mid") && suffix != QStringLiteral("midi")) return QString();
    return path;
}

void MidiPanel::dragEnterEvent(QDragEnterEvent *event){
    if(!droppedPath(event).isEmpty()) event->acceptProposedAction();
}

void MidiPanel::dropEvent(QDropEvent *event){
    const QString path = droppedPath(event);
    if(path.isEmpty()) return;
    event->acceptProposedAction();
    emit fileDropped(path);
}
