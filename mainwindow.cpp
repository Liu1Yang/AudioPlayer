#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileDialog>   // 文件选择对话框
#include <QMessageBox> // 提示弹窗
#include <QMimeData>  // 拖拽文件数据
#include <QDir>    // 目录操作
#include <QStandardPaths>  // 系统路径
#include <QDateTime>   // 时间（本代码没用到，可能是预留）
#include <QRandomGenerator> // 生成随机数
#include <QSettings>
#include <QFile>
#include <QDir>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)   // 初始化UI界面
{
    ui->setupUi(this);   // 加载设计好的界面
    setWindowTitle("简历版音频播放器");   // 设置窗口标题

    // 1. 播放器初始化
    player = new QMediaPlayer(this); // 播放器对象（负责播放逻辑）
    audioOutput = new QAudioOutput(this); // 音频输出对象（负责声音）
    player->setAudioOutput(audioOutput);  // 把播放器和音频输出绑定
    // QMediaPlayer：Qt 官方播放音频 / 视频的核心类
    // QAudioOutput：Qt6 专门管理音量、音频输出的类

    audioOutput->setVolume(0.5);  // 默认音量 50%
    ui->volumeSlider->setValue(50);  // 滑块同步到50

    // 2. UI 按钮连接
    connect(ui->btnOpen,   &QPushButton::clicked, this, &MainWindow::onOpenClicked);
    connect(ui->btnPlay,   &QPushButton::clicked, this, &MainWindow::onPlayClicked);
    connect(ui->btnPause,  &QPushButton::clicked, this, &MainWindow::onPauseClicked);
    connect(ui->btnStop,   &QPushButton::clicked, this, &MainWindow::onStopClicked);
    connect(ui->btnNext,   &QPushButton::clicked, this, &MainWindow::onNextClicked);
    connect(ui->btnPrev,   &QPushButton::clicked, this, &MainWindow::onPrevClicked);
    // connect 是 Qt 核心机制：按钮点击 → 触发对应函数。
    // 比如点 “打开”，就执行 onOpenClicked。

    // 3. 播放器信号
    connect(player, &QMediaPlayer::positionChanged, this, &MainWindow::onPositionChanged);  // 播放进度改变 → 更新进度条
    connect(player, &QMediaPlayer::durationChanged, this, &MainWindow::onDurationChanged);  // 总时长获取 → 设置进度条范围
    connect(player, &QMediaPlayer::mediaStatusChanged, this, &MainWindow::onMediaStatusChanged); // 播放状态改变（如播放完毕）
    connect(player, &QMediaPlayer::metaDataChanged, this, &MainWindow::onMetaDataChanged);   // 歌曲信息/封面加载
    connect(ui->posSlider, &QSlider::sliderMoved, this, &MainWindow::onSliderMoved);  // 进度条拖动 → 跳转到对应时间
    connect(ui->volumeSlider, &QSlider::valueChanged, this, &MainWindow::onVolumeChanged);  // 音量条拖动 → 修改音量

    connect(ui->btnMode, &QPushButton::clicked, this, &MainWindow::onModeSwitchClicked); // 切换模式

    // 4. 启用拖拽支持
    setAcceptDrops(true);

    // 5. 系统托盘
    setupTrayIcon();

    // 设置初始模式
    currentMode = Sequential;
    // 把按钮文字显示为当前模式
    ui->btnMode->setText("顺序播放");
    // 可以加一个按钮显示当前模式（先不做，后面建议）
    // ---------- 读取上次播放状态（完整列表） ----------
    QString configPath = "D:/project/AudioPlayer/config.ini";
    QSettings settings(configPath, QSettings::IniFormat);

    // 1. 读取播放列表
    QStringList playlistStrings = settings.value("playlist").toStringList();
    if (!playlistStrings.isEmpty()) {
        // 清空当前列表，加载保存的列表
        playlist.clear();
        for (const QString &path : playlistStrings) {
            if (QFile::exists(path)) {
                playlist.append(QUrl::fromLocalFile(path));
            }
        }

        // 如果加载后列表不为空，恢复播放
        if (!playlist.isEmpty()) {
            // 2. 读取索引（防止越界）
            int savedIndex = settings.value("currentIndex", 0).toInt();
            if (savedIndex >= playlist.size()) {
                savedIndex = 0; // 越界则重置
            }
            currentIndex = savedIndex;

            // 3. 加载歌曲并恢复进度
            player->setSource(playlist[currentIndex]);
            qint64 lastPos = settings.value("lastPos", 0).toLongLong();
            if (lastPos > 0) {
                player->setPosition(lastPos);
            }
            player->play();
        }
    }
}

MainWindow::~MainWindow()  // 析构函数：关闭窗口时释放资源  Qt 自动管理大部分内存，这里只需要清理界面。
{
    delete ui;
}

// ---------- 播放列表和文件管理 ----------
void MainWindow::onOpenClicked()
{
    // 弹出选择框，支持 mp3/wav/flac/m4a
    QStringList files = QFileDialog::getOpenFileNames(this,
                                                      "选择音频文件", "",
                                                      "音频文件 (*.mp3 *.wav *.flac *.m4a)");

    if (files.isEmpty()) return;  // 没选文件就返回
    loadPlaylist(files); // 加载到播放列表
}

void MainWindow::loadPlaylist(const QStringList &files)
{
    playlist.clear();  // 清空旧列表
    for(const QString &f : files) {
         // 把本地文件路径转成 Qt 能播放的 URL
        playlist.append(QUrl::fromLocalFile(f));
    }
    currentIndex = 0; // 默认从第一首开始
    playFileAtIndex(currentIndex);
}

void MainWindow::playFileAtIndex(int index)
{
     // 越界判断
    if (index < 0 || index >= playlist.size()) return;
    currentIndex = index;
    player->setSource(playlist[index]); // 设置播放源
    player->play(); // 开始播放
}

// ---------- 播放控制 ----------
void MainWindow::onPlayClicked()
{
    if (playlist.isEmpty()) {
        QMessageBox::warning(this, "提示", "请先打开音频文件！");
        return;
    }
    player->play();
}

// 暂停
void MainWindow::onPauseClicked()
{
    player->pause();
}

// 停止
void MainWindow::onStopClicked()
{
    player->stop();
    ui->posSlider->setValue(0); // 进度条归零
}

// 下一曲（循环播放）
void MainWindow::onNextClicked()
{
    if (playlist.isEmpty()) return;
    int nextIndex = (currentIndex + 1) % playlist.size();
    playFileAtIndex(nextIndex);
}

// 上一曲（循环播放）
void MainWindow::onPrevClicked()
{
    if (playlist.isEmpty()) return;
    int prevIndex = (currentIndex - 1 + playlist.size()) % playlist.size();
    playFileAtIndex(prevIndex);
}

// ---------- 进度与音量 ----------
void MainWindow::onPositionChanged(qint64 pos)  // 播放进度实时更新
{
    if (!isUserDragging) {  // isUserDragging：防止用户拖动进度条时，进度条自己跳动
        ui->posSlider->setValue(pos);
    }
}

void MainWindow::onDurationChanged(qint64 dur) // 获取歌曲总时长
{
    ui->posSlider->setRange(0, dur);
}

void MainWindow::onSliderMoved(qint64 pos) // 拖动进度条跳转播放位置
{
    isUserDragging = true;
    player->setPosition(pos); // 跳转到指定时间
    isUserDragging = false;
}

void MainWindow::onVolumeChanged(int vol) // 音量条控制音量
{
    audioOutput->setVolume(vol / 100.0);
}

// ---------- 元数据（封面 + 标题） ----------
void MainWindow::onMetaDataChanged()
{
    updateMetaDisplay();
}

void MainWindow::updateMetaDisplay()
{
    QMediaMetaData meta = player->metaData(); // 获取歌曲元数据

     // 读取 歌曲名、艺术家
    // Qt 6 正确的元数据Key
    QString title = meta.stringValue(QMediaMetaData::Title);
    QString artist = meta.stringValue(QMediaMetaData::ContributingArtist);

    // 显示标题和艺术家
    if (!title.isEmpty() && !artist.isEmpty()) {
        ui->labelInfo->setText(artist + " - " + title);
    } else if (!title.isEmpty()) {
        ui->labelInfo->setText(title);
    } else {
        if (!playlist.isEmpty() && currentIndex >= 0 && currentIndex < playlist.size()) {
            QFileInfo info(playlist[currentIndex].toString());
            ui->labelInfo->setText(info.fileName());
        } else {
            ui->labelInfo->setText("未知歌曲");
        }
    }

    // 显示专辑封面（Qt 6 正确写法）
    if (ui->albumCover) {
        QImage cover = meta.value(QMediaMetaData::CoverArtImage).value<QImage>();
        if (!cover.isNull()) {
            ui->albumCover->setPixmap(QPixmap::fromImage(cover.scaled(200, 200, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
        } else {
            ui->albumCover->clear();
            ui->albumCover->setText("无封面"); // 可选：给空状态加提示文字
        }
    }
}
// ---------- 播放状态切换 ----------
void MainWindow::onMediaStatusChanged(QMediaPlayer::MediaStatus status)
{
    if (status == QMediaPlayer::EndOfMedia) {
        switch (currentMode) {
        case Sequential:
            if (currentIndex < playlist.size() - 1) {
                onNextClicked();
            }
            break;
        case Loop:
            onNextClicked();
            break;
        case SingleLoop:
            player->play();
            break;
        case Random:
            // 随机播放：随机选一首
            if (!playlist.isEmpty()) {
                int randomIndex = QRandomGenerator::global()->bounded(playlist.size());
                playFileAtIndex(randomIndex);
            }
            break;
        }
    }
}

void MainWindow::onModeSwitchClicked()
{
    // 循环切换模式
    switch (currentMode) {
    case Sequential: currentMode = Loop; break;
    case Loop: currentMode = SingleLoop; break;
    case SingleLoop: currentMode = Random; break;
    case Random: currentMode = Sequential; break;
    }

    // 更新按钮文字显示当前模式
    QString modeText;
    switch (currentMode) {
    case Sequential: modeText = "顺序播放"; break;
    case Loop: modeText = "列表循环"; break;
    case SingleLoop: modeText = "单曲循环"; break;
    case Random: modeText = "随机播放"; break;
    }
    ui->btnMode->setText(modeText);
}

// ---------- 系统托盘 ----------
void MainWindow::setupTrayIcon()
{
    trayIcon = new QSystemTrayIcon(QIcon(":/icon.png"), this);
    trayIcon->setToolTip("音频播放器");

    // 托盘右键菜单
    QMenu *trayMenu = new QMenu(this);
    trayMenu->addAction("打开", this, &MainWindow::onOpenClicked);
    trayMenu->addAction("播放/暂停", [this](){
        if (player->playbackState() == QMediaPlayer::PlayingState) {
            player->pause();
        } else {
            player->play();
        }
    });
    trayMenu->addAction("退出", qApp, &QApplication::quit);

    trayIcon->setContextMenu(trayMenu);
    // 双击托盘 → 显示窗口
    connect(trayIcon, &QSystemTrayIcon::activated, this, &MainWindow::onTrayIconActivated);
    trayIcon->show();
}

void MainWindow::onTrayIconActivated(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::DoubleClick) {
        this->showNormal();
    }
}

// 允许拖拽进入 直接把音频文件拖进窗口就能播放
void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

// 拖拽松开后加载文件
void MainWindow::dropEvent(QDropEvent *event)
{
    QList<QUrl> urls = event->mimeData()->urls();
    if (urls.isEmpty()) return;

    QStringList files;
    for(const QUrl &url : urls) {
        files.append(url.toLocalFile());
    }
    loadPlaylist(files);
}

// ---------- 关闭窗口时保存播放状态 ----------
void MainWindow::closeEvent(QCloseEvent *event)
{
    // 直接指定项目根目录的绝对路径
    QString configPath = "D:/project/AudioPlayer/config.ini";
    QSettings settings(configPath, QSettings::IniFormat);

    // 1. 保存播放列表（把 QUrl 列表转成 QStringList 存储）
    QStringList playlistStrings;
    for (const QUrl &url : playlist) {
        playlistStrings.append(url.toLocalFile()); // 存本地路径，避免 file:// 协议
    }
    settings.setValue("playlist", playlistStrings);

    // 2. 保存当前索引
    settings.setValue("currentIndex", currentIndex);

    // 3. 保存当前进度
    settings.setValue("lastPos", player->position());

    event->accept();
}