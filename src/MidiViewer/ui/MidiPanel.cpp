#include "MidiPanel.h"
#include "TimeEdit.h"
#include "PianoRollView.h"
#include "MidiViewer/MidiTime.h"
#include "MidiViewer/MidiReader.h"
#include "MidiViewer/MidiSelection.h"
#include "MidiViewer/MidiTime.h"

#include <QCheckBox>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QMimeData>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QSlider>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>

namespace {
constexpr int kSpacing     = 8;
constexpr int kButtonSize  = 28;
constexpr int kTrackListHeight = 120;
constexpr int kSwatchSize  = 12;
constexpr int kDefaultVolume = 80;
constexpr int kVolumeWidth = 90;

constexpr const char *kPanelStyle = R"QSS(
QLabel { background: transparent; }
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
QCheckBox { color: #e6e8ec; spacing: 6px; }
QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid #5b6270; border-radius: 4px; background-color: #14161b; }
QCheckBox::indicator:checked { background-color: #6c8cff; border: 1px solid #6c8cff; }
QSlider::groove:horizontal { height: 4px; background: #2a2e38; border-radius: 2px; }
QSlider::sub-page:horizontal { background: #6c8cff; border-radius: 2px; }
QSlider::handle:horizontal { width: 12px; height: 12px; margin: -4px 0; border-radius: 6px; background: #e6e8ec; }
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
    page->installEventFilter(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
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
    m_trackList->setMaximumHeight(kTrackListHeight);
    m_trackList->setIconSize(QSize(kSwatchSize, kSwatchSize));
    tracksLayout->addWidget(m_trackList, 1);
    auto *trackButtons = new QHBoxLayout;
    auto *allButton = makeButton(tr("выбрать все"), "secondary", m_tracksBox);
    auto *noneButton = makeButton(tr("снять все"), "secondary", m_tracksBox);
    trackButtons->addWidget(allButton);
    trackButtons->addWidget(noneButton);
    trackButtons->addStretch();
    tracksLayout->addLayout(trackButtons);
    layout->addWidget(m_tracksBox);

    auto *rollBar = new QHBoxLayout;
    rollBar->setSpacing(kSpacing);
    auto *zoomOut = makeButton(QStringLiteral("−"), "secondary", page);
    auto *zoomIn = makeButton(QStringLiteral("+"), "secondary", page);
    auto *fitButton = makeButton(tr("вписать"), "secondary", page);
    zoomOut->setToolTip(tr("Уменьшить масштаб"));
    zoomIn->setToolTip(tr("Увеличить масштаб"));
    for(QPushButton *button : {zoomOut, zoomIn}){
        button->setFixedSize(kButtonSize, kButtonSize);
        button->setStyleSheet(QStringLiteral("padding: 0px;"));
    }
    auto *rollHint = makeLabel(tr("Перетащите по нотам, чтобы выделить промежуток. Ctrl + колесо — масштаб."), "midiMuted", page);
    rollBar->addWidget(zoomOut);
    rollBar->addWidget(zoomIn);
    rollBar->addWidget(fitButton);
    rollBar->addWidget(rollHint, 1);
    layout->addLayout(rollBar);

    m_roll = new PianoRollView(page);
    layout->addWidget(m_roll, 1);

    m_player = new MidiPlayer(this);
    QSettings settings;

    auto *playRow = new QHBoxLayout;
    playRow->setSpacing(kSpacing);
    m_playButton = makeButton(QString(), "primary", page);
    m_playButton->setMinimumWidth(110);
    m_stopButton = makeButton(QStringLiteral("■"), "secondary", page);
    m_stopButton->setFixedSize(kButtonSize, kButtonSize);
    m_stopButton->setStyleSheet(QStringLiteral("padding: 0px;"));
    m_stopButton->setToolTip(tr("Остановить"));
    m_timeLabel = makeLabel(QString(), "midiMuted", page);
    m_timeLabel->setWordWrap(false);
    auto *volumeSlider = new QSlider(Qt::Horizontal, page);
    volumeSlider->setRange(0, 100);
    volumeSlider->setFixedWidth(kVolumeWidth);
    volumeSlider->setToolTip(tr("Громкость"));
    playRow->addWidget(m_playButton);
    playRow->addWidget(m_stopButton);
    playRow->addWidget(m_timeLabel);
    playRow->addStretch();
    playRow->addWidget(new QLabel(tr("Громкость"), page));
    playRow->addWidget(volumeSlider);
    layout->addLayout(playRow);

    auto *optionsRow = new QHBoxLayout;
    optionsRow->setSpacing(kSpacing);
    auto *rangeOnly = new QCheckBox(tr("только промежуток"), page);
    auto *loop = new QCheckBox(tr("повтор"), page);
    auto *soundFontButton = makeButton(tr("SoundFont…"), "secondary", page);
    optionsRow->addWidget(rangeOnly);
    optionsRow->addWidget(loop);
    optionsRow->addStretch();
    optionsRow->addWidget(soundFontButton);
    layout->addLayout(optionsRow);

    m_soundLabel = makeLabel(QString(), "midiMuted", page);
    layout->addWidget(m_soundLabel);

    const int volume = settings.value(QStringLiteral("audio/volume"), kDefaultVolume).toInt();
    volumeSlider->setValue(volume);
    rangeOnly->setChecked(settings.value(QStringLiteral("audio/rangeOnly"), true).toBool());
    loop->setChecked(settings.value(QStringLiteral("audio/loop"), false).toBool());
    m_player->setVolume(volume);
    m_player->setRangeOnly(rangeOnly->isChecked());
    m_player->setLoop(loop->isChecked());
    updateSoundLabel();
    updatePlayButton();
    updateTimeLabel(0.0);

    connect(m_playButton, &QPushButton::clicked, m_player, &MidiPlayer::toggle);
    connect(m_stopButton, &QPushButton::clicked, m_player, &MidiPlayer::stop);
    connect(volumeSlider, &QSlider::valueChanged, this, [this](int value){
        m_player->setVolume(value);
        QSettings().setValue(QStringLiteral("audio/volume"), value);
    });
    connect(rangeOnly, &QCheckBox::toggled, this, [this](bool on){
        m_player->setRangeOnly(on);
        QSettings().setValue(QStringLiteral("audio/rangeOnly"), on);
    });
    connect(loop, &QCheckBox::toggled, this, [this](bool on){
        m_player->setLoop(on);
        QSettings().setValue(QStringLiteral("audio/loop"), on);
    });
    connect(soundFontButton, &QPushButton::clicked, this, [this]{
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Выбор SoundFont"), QFileInfo(m_player->soundFontPath()).absolutePath(),
            tr("SoundFont (*.sf2 *.SF2)"));
        if(path.isEmpty()) return;
        if(!m_player->loadSoundFont(path)){
            m_soundLabel->setStyleSheet(QStringLiteral("color: #ff7b7b;"));
            m_soundLabel->setText(tr("Не удалось загрузить «%1»").arg(QFileInfo(path).fileName()));
        }
    });
    connect(m_player, &MidiPlayer::stateChanged, this, [this]{ updatePlayButton(); });
    connect(m_player, &MidiPlayer::positionChanged, this, [this](double position){
        m_roll->setPlayhead(position);
        updateTimeLabel(position);
    });
    connect(m_player, &MidiPlayer::soundSourceChanged, this, &MidiPanel::updateSoundLabel);
    connect(m_player, &MidiPlayer::errorOccurred, this, [this](const QString &message){
        m_soundLabel->setStyleSheet(QStringLiteral("color: #ff7b7b;"));
        m_soundLabel->setText(message);
    });
    connect(m_roll, &PianoRollView::seekRequested, m_player, &MidiPlayer::seek);

    auto *range = new QGridLayout;
    range->setHorizontalSpacing(kSpacing);
    m_fromEdit = new TimeEdit(page);
    m_toEdit = new TimeEdit(page);
    auto *wholeButton = makeButton(tr("весь файл"), "secondary", page);
    range->addWidget(new QLabel(tr("Начало:"), page), 0, 0);
    range->addWidget(m_fromEdit, 0, 1);
    range->addWidget(new QLabel(tr("Конец:"), page), 1, 0);
    range->addWidget(m_toEdit, 1, 1);
    range->addWidget(wholeButton, 1, 2);
    range->setColumnStretch(3, 1);
    layout->addLayout(range);

    m_errorLabel = makeLabel(QString(), "midiError", page);
    m_errorLabel->hide();
    layout->addWidget(m_errorLabel);
    m_previewLabel = makeLabel(QString(), "midiMuted", page);
    layout->addWidget(m_previewLabel);
    m_fillButton = makeButton(tr("заполнить сет"), "primary", page);
    layout->addWidget(m_fillButton, 0, Qt::AlignLeft);

    connect(closeButton, &QPushButton::clicked, this, &MidiPanel::closeRequested);
    connect(m_tracksToggle, &QToolButton::toggled, this, [this](bool open){
        m_tracksToggle->setArrowType(open ? Qt::DownArrow : Qt::RightArrow);
        m_tracksBox->setVisible(open);
    });
    connect(m_trackList, &QListWidget::itemChanged, this, [this]{ commitTracks(); });
    connect(allButton, &QPushButton::clicked, this, [this]{ checkAll(true); });
    connect(noneButton, &QPushButton::clicked, this, [this]{ checkAll(false); });
    connect(m_fromEdit, &TimeEdit::edited, this, &MidiPanel::commitRange);
    connect(m_toEdit, &TimeEdit::edited, this, &MidiPanel::commitRange);
    connect(m_fromEdit, &TimeEdit::completed, m_toEdit, &TimeEdit::focusFirst);
    connect(wholeButton, &QPushButton::clicked, this, &MidiPanel::selectWholeFile);
    connect(zoomOut, &QPushButton::clicked, m_roll, &PianoRollView::zoomOut);
    connect(zoomIn, &QPushButton::clicked, m_roll, &PianoRollView::zoomIn);
    connect(fitButton, &QPushButton::clicked, m_roll, &PianoRollView::fitAll);
    connect(m_roll, &PianoRollView::rangeEdited, this, [this](double from, double to, bool finished){
        m_state.from = from;
        m_state.to = to;
        m_fromEdit->setSeconds(from);
        m_toEdit->setSeconds(to);
        m_player->setRange(from, to);
        m_errorLabel->hide();
        updatePreview();
        if(finished) emit selectionChanged(m_state);
    });
    connect(m_roll, &PianoRollView::rangeResetRequested, this, &MidiPanel::selectWholeFile);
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
        emit stateInitialized(m_state);
    }
    showState();
}

void MidiPanel::load(){
    m_song.reset();
    m_roll->setSong(nullptr);
    m_player->setSong(nullptr);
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
    m_roll->setSong(&*m_song);
    m_player->setSong(&*m_song);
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
        QPixmap swatch(kSwatchSize, kSwatchSize);
        swatch.fill(track.isDrums() ? QColor(QStringLiteral("#5b6270")) : PianoRollView::trackColor(static_cast<int>(i)));
        item->setIcon(QIcon(swatch));
    }
}

void MidiPanel::showState(){
    const QSignalBlocker blocker(m_trackList);
    for(int i = 0; i < m_trackList->count(); ++i){
        const bool on = std::find(m_state.tracks.begin(), m_state.tracks.end(), i) != m_state.tracks.end();
        m_trackList->item(i)->setCheckState(on ? Qt::Checked : Qt::Unchecked);
    }
    for(TimeEdit *edit : {m_fromEdit, m_toEdit})
        edit->setHoursVisible(m_song->duration >= 3600.0);
    m_fromEdit->setSeconds(m_state.from);
    m_toEdit->setSeconds(m_state.to);
    m_errorLabel->hide();
    m_roll->setTracks(m_state.tracks);
    m_roll->setRange(m_state.from, m_state.to);
    m_player->setTracks(m_state.tracks);
    m_player->setRange(m_state.from, m_state.to);
    updatePreview();
}

void MidiPanel::commitTracks(){
    m_state.tracks.clear();
    for(int i = 0; i < m_trackList->count(); ++i)
        if(m_trackList->item(i)->checkState() == Qt::Checked) m_state.tracks.push_back(i);
    m_roll->setTracks(m_state.tracks);
    m_player->setTracks(m_state.tracks);
    emit selectionChanged(m_state);
    updatePreview();
}

void MidiPanel::commitRange(){
    if(!m_song) return;
    for(TimeEdit *edit : {m_fromEdit, m_toEdit})
        if(edit->seconds() > m_song->duration) edit->setSeconds(m_song->duration);

    const double from = m_fromEdit->seconds();
    const double to = m_toEdit->seconds();
    if(from >= to){
        m_errorLabel->setText(tr("Начало должно быть раньше конца"));
        m_errorLabel->show();
        m_fillButton->setEnabled(false);
        return;
    }
    m_errorLabel->hide();
    m_state.from = from;
    m_state.to = to;
    m_roll->setRange(from, to);
    m_player->setRange(from, to);
    emit selectionChanged(m_state);
    updatePreview();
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
    emit selectionChanged(m_state);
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
    m_fillButton->setEnabled(pcs.size() > 0 && m_errorLabel->isHidden());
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
    if(droppedPath(event).isEmpty()) return;
    setDropHighlighted(true);
    event->acceptProposedAction();
}

void MidiPanel::dragLeaveEvent(QDragLeaveEvent *event){
    setDropHighlighted(false);
    event->accept();
}

void MidiPanel::dropEvent(QDropEvent *event){
    const QString path = droppedPath(event);
    setDropHighlighted(false);
    if(path.isEmpty()) return;
    event->acceptProposedAction();
    emit fileDropped(path);
}

void MidiPanel::setDropHighlighted(bool highlighted){
    m_dropHighlighted = highlighted;
    m_emptyPage->update();
}

bool MidiPanel::eventFilter(QObject *watched, QEvent *event){
    if(watched == m_emptyPage && event->type() == QEvent::Paint){
        QPainter p(m_emptyPage);
        p.fillRect(m_emptyPage->rect(), QColor(QStringLiteral("#14161b")));
        if(m_dropHighlighted){
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(QPen(QColor(QStringLiteral("#6c8cff")), 2, Qt::DashLine));
            p.drawRoundedRect(QRectF(m_emptyPage->rect()).adjusted(4, 4, -4, -4), 12, 12);
        }
    }
    return QWidget::eventFilter(watched, event);
}

void MidiPanel::togglePlayback(){
    if(m_song) m_player->toggle();
}

void MidiPanel::updateTimeLabel(double position){
    const double total = m_song ? m_song->duration : 0.0;
    m_timeLabel->setText(QStringLiteral("%1 / %2")
        .arg(QString::fromStdString(MidiTime::format(std::max(position, 0.0))),
             QString::fromStdString(MidiTime::format(total))));
}

void MidiPanel::updateSoundLabel(){
    m_soundLabel->setStyleSheet(QString());
    if(m_player->usesSoundFont())
        m_soundLabel->setText(tr("Звук: %1").arg(QFileInfo(m_player->soundFontPath()).fileName()));
    else
        m_soundLabel->setText(tr("Звук: встроенный синтезатор. Для звучания настоящих инструментов выберите SoundFont (.sf2)."));
}

void MidiPanel::updatePlayButton(){
    const bool playing = m_player->state() == MidiPlayer::State::Playing;
    m_playButton->setText(playing ? tr("⏸ пауза") : tr("▶ играть"));
    m_stopButton->setEnabled(m_player->state() != MidiPlayer::State::Stopped);
}
