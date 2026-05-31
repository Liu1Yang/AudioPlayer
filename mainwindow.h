// 作用：防止代码被重复包含编译报错，所有头文件必须写。
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// 这些是功能依赖，缺一个都无法编译。
#include <QMainWindow>
#include <QMediaPlayer>       // 播放核心
#include <QAudioOutput>      // 音量输出
#include <QList>             // 播放列表
#include <QUrl>              // 文件路径
#include <QSystemTrayIcon>   // 系统托盘
#include <QMediaMetaData>    // 歌曲封面、标题
#include <QDragEnterEvent>  // 拖拽
#include <QDropEvent>

// UI 界面声明 作用：告诉编译器：界面文件（ui 设计器）里有一个 MainWindow 类。
QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow  // 主窗口类定义  QMainWindow：主窗口基类 。 Q_OBJECT：必须加，Qt 信号槽机制需要
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);  // 创建窗口
    ~MainWindow();                          // 销毁窗口

protected:
    void closeEvent(QCloseEvent *event) override; // 记忆功能
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void onOpenClicked();                 // 打开文件
    void onPlayClicked();                 // 播放
    void onPauseClicked();                // 暂停
    void onStopClicked();                 // 停止
    void onNextClicked();                 // 下一首
    void onPrevClicked();                 // 上一首

    void onPositionChanged(qint64 pos);   // 进度更新
    void onDurationChanged(qint64 dur);   // 时长更新
    void onSliderMoved(qint64 pos);       // 拖动进度条
    void onVolumeChanged(int vol);        // 音量调节

    void onMediaStatusChanged(QMediaPlayer::MediaStatus status); // 状态变化
    void onMetaDataChanged();             // 元数据更新（封面、标题）

    void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason); // 托盘点击

    void onModeSwitchClicked();

private:
    void loadPlaylist(const QStringList &files);     // 加载文件到播放列表
    void playFileAtIndex(int index);                 // 播放指定索引
    void updateMetaDisplay();                        // 更新封面和标题
    void setupTrayIcon();                            // 初始化系统托盘

    // 在 MainWindow 类的 private 区域添加
    enum PlayMode { Sequential, Loop, SingleLoop, Random };
    PlayMode currentMode = Sequential;

    Ui::MainWindow *ui;
    QMediaPlayer *player;
    QAudioOutput *audioOutput;
    QSystemTrayIcon *trayIcon;

    // 播放列表逻辑
    QList<QUrl> playlist;
    int currentIndex = -1;
    bool isUserDragging = false;
};

#endif // MAINWINDOW_H