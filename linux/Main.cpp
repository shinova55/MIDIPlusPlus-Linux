#include "Player.hpp"
#include "Transpose.h"
#include "Focus.hpp"
#include <QtWidgets>
#include <QtConcurrent>
#include <QLocalServer>
#include <QLocalSocket>
#include <csignal>

namespace {
volatile std::sig_atomic_t terminating = 0;
void terminate_handler(int) { terminating = 1; }

class Spectrum : public QWidget {
    Player& player;
    std::array<int,32> levels{};
    std::array<uint32_t,128> previous{};
public:
    Spectrum(Player& p):player(p){setMinimumSize(160,48);setAccessibleName("Note activity spectrum");}
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.fillRect(rect(), QColor("#17171d"));
        auto hits=player.hits();
        for(int i=0;i<32;++i){
            levels[i]=std::max(0,levels[i]-1);
            for(int k=i*4;k<i*4+4;++k)
                if(previous[k]!=hits[k]) levels[i]=1+(hits[k]&127)/16;
            for(int j=0;j<8;++j)
                painter.fillRect(i*width()/32,(7-j)*height()/8,width()/32-1,height()/8-1,
                                 j<levels[i]? QColor("#54cf71"):QColor("#303038"));
        }
        previous=hits;
    }
};

class Window : public QWidget {
    Player player;
    std::unique_ptr<Focus> focus;
    midi::Config& cfg=midi::Config::getInstance();
    QString configPath;
    QSettings prefs;
    QListWidget library;
    QTableWidget tracks;
    QLabel title, status;
    QLCDNumber lcd{8};
    Spectrum spectrum{player};
    QSlider timeline{Qt::Horizontal};
    QCheckBox guard{"Sober only"}, dark{"Dark theme"}, compact{"Compact"}, next{"Auto next"};
    QPushButton play{"Play"}, stop{"Stop all keys"};
    QTimer arm, refresh;
    QFutureWatcher<std::shared_ptr<Song>> loader;
    std::atomic<bool> cancel{};
    QString pending;
    bool loading=false;
    bool continueAfterLoad=false;
    int64_t loopA=0, loopB=0;
    QComboBox loop;
    void log(QString text){status.setText(text);}
    void save(){
        cfg.playlistFiles.clear();
        for(int i=0;i<library.count();++i) cfg.playlistFiles.push_back(library.item(i)->data(Qt::UserRole).toString().toStdString());
        cfg.ui.darkMode=dark.isChecked(); cfg.ui.compact=compact.isChecked();
        try {cfg.saveToFile(configPath.toStdString());} catch(const std::exception& e){log(e.what());}
    }
    void enqueue(QString path){
        if(!QFileInfo(path).isFile() || !QRegularExpression("\\.midi?$",QRegularExpression::CaseInsensitiveOption).match(path).hasMatch())return;
        for(int i=0;i<library.count();++i) if(library.item(i)->data(Qt::UserRole)==path)return;
        auto* item=new QListWidgetItem(QFileInfo(path).fileName(),&library);
        item->setData(Qt::UserRole,path);
    }
    void load(QString path){
        panic(); player.load(nullptr); tracks.setRowCount(0); title.setText("Loading…");
        if(loading){pending=path;cancel=true;return;}
        cancel=false;loading=true;
        LoadOptions opt{cfg.playback.noteHandlingMode,cfg.legit,cfg.midi.DETECT_DRUMS};
        loader.setFuture(QtConcurrent::run([this,path,opt]{return load_song(path.toStdString(),opt,nullptr,&cancel);}));
    }
    void loaded(){
        loading=false;
        if(!pending.isEmpty()){load(std::exchange(pending,{}));return;}
        try {
            auto s=loader.result(); if(!s)return;
            player.load(s);
            title.setText(QString::fromStdString(s->path.filename().string()));
            QSignalBlocker blocked(tracks);
            tracks.setRowCount(s->tracks.size());
            for(int i=0;i<tracks.rowCount();++i){
                const auto& t=s->tracks[i];
                for(int j=0;j<2;++j){
                    auto* check=new QTableWidgetItem;
                    check->setFlags(Qt::ItemIsEnabled|Qt::ItemIsUserCheckable|Qt::ItemIsSelectable);
                    check->setCheckState(Qt::Unchecked); tracks.setItem(i,j,check);
                }
                QStringList cells={QString::fromStdString(t.name),QString::fromStdString(t.instrument),QString::number(t.notes),""};
                for(int j=0;j<cells.size();++j)tracks.setItem(i,2+j,new QTableWidgetItem(cells[j]));
            }
            loopA=0;loopB=s->length;updateLoop();
            log(QString("%1 notes · %2 BPM · %3 tracks").arg(s->notes).arg(s->bpm).arg(s->tracks.size()));
            prefs.setValue("last",QString::fromStdString(s->path.string()));
            if(std::exchange(continueAfterLoad,false) && guard.isChecked() && focus->sober())player.play();
        } catch(const std::exception& e){title.setText("Load failed");log(e.what());}
        catch(...){title.setText("Load failed");log("Unable to read MIDI file");}
    }
    void updateLoop(){player.set_loop(loop.currentIndex(),loopA,loopB);}
    void start(){
        if(!player.song())return;
        if(guard.isChecked() && !focus->sober()){log("Select the Sober piano and press Play again using your compositor shortcut.");return;}
        try{input::open_keyboard();player.play();log(guard.isChecked()?"Playing to focused Sober":"Playing to focused application · focus guard off");}
        catch(const std::exception& e){log(e.what());}
    }
public:
    void panic(){arm.stop();continueAfterLoad=false;player.pause();player.release();player.seek(0);log("Stopped");}
    bool control(QString command){
        if(command=="panic" || command=="stop") panic();
        else if(command=="play-pause"){
            if(arm.isActive() || player.playing()){arm.stop();player.pause();log("Paused");}
            else if(player.song()){
                if(guard.isChecked() && focus->sober())start();
                else {log("Playback in 3 seconds · focus the piano now");arm.start(3000);}
            }
        } else if(command=="seek-forward")player.skip(10000000000LL);
        else if(command=="seek-backward")player.skip(-10000000000LL);
        else return false;
        return true;
    }
    void add(QStringList paths){
        int initial=library.count(); for(auto& p:paths)enqueue(QFileInfo(p).absoluteFilePath());
        if(library.count()>initial) library.setCurrentRow(initial);
    }
    Window(){
        setWindowTitle("MIDI++ v1.0.6 · Unofficial Linux port");setAcceptDrops(true);resize(940,580);
        auto dir=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
        if(!QDir().mkpath(dir))throw std::runtime_error("Cannot create configuration directory");
        configPath=dir+"/config.json";
        auto warnings=cfg.loadFromFile(configPath.toStdString());
        out::reload();
        player.set_batching(cfg.playback.batchMs);
        auto* root=new QVBoxLayout(this);
        auto* upper=new QHBoxLayout;root->addLayout(upper);
        auto* lib=new QGroupBox("Library");upper->addWidget(lib,1);
        auto* left=new QVBoxLayout(lib);left->addWidget(&library);
        auto button=[this](QBoxLayout* row,QString name,auto f){
            auto* b=new QPushButton(name);row->addWidget(b);connect(b,&QPushButton::clicked,this,f);return b;
        };
        button(left,"Add MIDI files…",[this]{add(QFileDialog::getOpenFileNames(this,"Open MIDI",{},"MIDI (*.mid *.midi *.MID *.MIDI)"));});
        button(left,"Add library folder…",[this]{
            auto dir=QFileDialog::getExistingDirectory(this,"Music library",prefs.value("folder").toString());
            if(dir.isEmpty())return; prefs.setValue("folder",dir);QStringList files;
            for(auto f:QDir(dir).entryList(QDir::Files,QDir::Name)) files<<QDir(dir).filePath(f);
            add(files);
        });
        auto* nav=new QHBoxLayout;left->addLayout(nav);
        button(nav,"Previous",[this]{library.setCurrentRow(std::max(0,library.currentRow()-1));});
        button(nav,"Next",[this]{if(library.currentRow()+1<library.count())library.setCurrentRow(library.currentRow()+1);});
        auto* deck=new QGroupBox("Now playing");upper->addWidget(deck,3);
        auto* controls=new QVBoxLayout(deck);
        title.setText("Choose a MIDI file");title.setTextFormat(Qt::PlainText);
        controls->addWidget(&title);
        auto* display=new QHBoxLayout;controls->addLayout(display);display->addWidget(&lcd);display->addWidget(&spectrum);
        auto* row=new QHBoxLayout;controls->addLayout(row);
        row->addWidget(&play);connect(&play,&QPushButton::clicked,[this]{control("play-pause");});
        button(row,"Restart",[this]{panic();control("play-pause");});
        button(row,"−10s",[this]{control("seek-backward");});button(row,"+10s",[this]{control("seek-forward");});
        row->addWidget(&stop);connect(&stop,&QPushButton::clicked,[this]{panic();});
        timeline.setRange(0,10000);timeline.setAccessibleName("Song position");controls->addWidget(&timeline);
        connect(&timeline,&QSlider::sliderReleased,[this]{if(auto s=player.song())player.seek(s->length*(timeline.value()/10000.0));});
        auto* options=new QVBoxLayout;controls->addLayout(options);
        row=new QHBoxLayout;options->addLayout(row);
        auto* speed=new QDoubleSpinBox;speed->setRange(.1,4);speed->setSingleStep(.1);speed->setValue(1);speed->setSuffix("×");row->addWidget(new QLabel("Tempo"));row->addWidget(speed);
        connect(speed,&QDoubleSpinBox::valueChanged,[this](double v){player.set_speed(v);});
        auto* key=new QSpinBox;key->setRange(-48,48);row->addWidget(new QLabel("Key"));row->addWidget(key);
        connect(key,&QSpinBox::valueChanged,[this](int v){player.set_key(v);});
        button(row,"Auto transpose",[this,key]{if(auto s=player.song())key->setValue(TransposeEngine{}.plan(*s).noteShift);});
        row=new QHBoxLayout;options->addLayout(row);row->addWidget(&loop);
        loop.addItems({"Loop off","Loop song","Loop A–B"});
        connect(&loop,&QComboBox::currentIndexChanged,[this]{updateLoop();});
        button(row,"Set A",[this]{loopA=std::max<int64_t>(0,player.position());updateLoop();});
        button(row,"Set B",[this]{loopB=player.position();updateLoop();});row->addWidget(&next);
        row=new QHBoxLayout;options->addLayout(row);
        auto* sustain=new QComboBox;sustain->addItems({"Sustain off","Pedal","Inverted pedal","Hold notes","Always"});
        sustain->setCurrentIndex(static_cast<int>(cfg.playback.sustain));row->addWidget(sustain);
        connect(sustain,&QComboBox::currentIndexChanged,[this](int v){cfg.playback.sustain=static_cast<midi::SustainMode>(v);out::reload();});
        auto* full=new QCheckBox("88 keys");full->setChecked(cfg.playback.keys88);row->addWidget(full);
        connect(full,&QCheckBox::toggled,[this](bool v){cfg.playback.keys88=v;out::reload();});
        row->addWidget(&guard);row->addWidget(&dark);row->addWidget(&compact);
        root->addWidget(&tracks);tracks.setColumnCount(6);tracks.setHorizontalHeaderLabels({"Mute","Solo","Track","Instrument","Notes","Level"});
        tracks.horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);tracks.setEditTriggers(QAbstractItemView::NoEditTriggers);
        connect(&tracks,&QTableWidget::itemChanged,[this](QTableWidgetItem* item){
            if(item->column()>1)return;
            bool solo=false;
            for(int i=0;i<tracks.rowCount();++i)solo|=tracks.item(i,1)->checkState()==Qt::Checked;
            for(int i=0;i<tracks.rowCount();++i)player.set_track_enabled(i,tracks.item(i,0)->checkState()!=Qt::Checked && (!solo || tracks.item(i,1)->checkState()==Qt::Checked));
        });
        status.setWordWrap(true);status.setTextFormat(Qt::PlainText);root->addWidget(&status);
        connect(&compact,&QCheckBox::toggled,[this,lib](bool v){lib->setVisible(!v);tracks.setVisible(!v);adjustSize();});
        connect(&dark,&QCheckBox::toggled,[this](bool v){setStyleSheet(v?"QWidget{background:#202026;color:#ededf4} QPushButton,QComboBox,QSpinBox,QDoubleSpinBox{background:#313139;padding:4px} QLCDNumber,QListWidget,QTableWidget{background:#19191d;selection-background-color:#315d41} QGroupBox{font-weight:bold}":"");});
        dark.setChecked(cfg.ui.darkMode!=0);compact.setChecked(cfg.ui.compact);
        focus=std::make_unique<Focus>([this]{if(focus && guard.isChecked() && player.playing() && !focus->sober()){player.pause();log("Paused · Sober lost focus");}});
        guard.setChecked(true);
        connect(&guard,&QCheckBox::toggled,[this](bool enabled){panic();if(!enabled)log("Focus guard off · output follows keyboard focus");});
        log(focus->available()?"COSMIC focus monitoring ready":"Focus detection unavailable · uncheck Sober only for manual playback");
        if(!warnings.empty())log(QString::fromStdString(warnings.front()));
        connect(&loader,&QFutureWatcherBase::finished,[this]{loaded();});
        arm.setSingleShot(true);connect(&arm,&QTimer::timeout,[this]{start();});
        player.start([this]{QMetaObject::invokeMethod(this,[this]{
            if(next.isChecked() && guard.isChecked() && focus->sober() && library.currentRow()+1<library.count()){
                library.setCurrentRow(library.currentRow()+1);continueAfterLoad=true;
            }
        },Qt::QueuedConnection);});
        connect(&refresh,&QTimer::timeout,[this]{
            if(terminating){close();return;}
            if(input::keyboard_failed() && player.playing()){panic();log("Virtual keyboard disconnected");}
            play.setText(player.playing()?"Pause":arm.isActive()?"Cancel":"Play");
            auto pos=std::max<int64_t>(0,player.position());auto sec=pos/1000000000;
            lcd.display(QString("%1:%2").arg(sec/60).arg(sec%60,2,10,QChar('0')));
            if(auto s=player.song(); s && s->length && !timeline.isSliderDown())timeline.setValue(10000.0*pos/s->length);
            spectrum.update();
            auto live=player.tracks();
            for(int i=std::max(0,tracks.rowAt(0));i<tracks.rowCount() && i<int(live.count) && tracks.rowViewportPosition(i)<tracks.viewport()->height();++i){
                auto& a=live.live[i];auto active=a.mask[0].load() || a.mask[1].load();
                tracks.item(i,5)->setText(active?QString((a.hit.load()&127)/16+1,QChar(0x2588)):QString());
            }
        });refresh.start(50);
        connect(&library,&QListWidget::currentRowChanged,[this](int i){if(i>=0)load(library.item(i)->data(Qt::UserRole).toString());});
        int last=0;for(auto& f:cfg.playlistFiles){enqueue(QString::fromStdString(f));if(QString::fromStdString(f)==prefs.value("last").toString())last=library.count()-1;}
        if(library.count()) library.setCurrentRow(last);
        for(auto [key,cmd]:{std::pair{Qt::Key_F1,"play-pause"},{Qt::Key_F2,"seek-backward"},{Qt::Key_F3,"seek-forward"},{Qt::Key_F4,"panic"}})
            connect(new QShortcut(QKeySequence(key),this),&QShortcut::activated,[this,cmd]{control(cmd);});
    }
    ~Window(){refresh.stop();arm.stop();cancel=true;loader.waitForFinished();player.shutdown();input::close_keyboard();save();}
    void dragEnterEvent(QDragEnterEvent* e) override{if(e->mimeData()->hasUrls())e->acceptProposedAction();}
    void dropEvent(QDropEvent* e) override{QStringList files;for(auto u:e->mimeData()->urls())files<<u.toLocalFile();add(files);}
};
}

int main(int argc,char** argv) try {
    bool remote = argc>=2 && std::string_view(argv[1])=="--control";
    std::unique_ptr<QCoreApplication> app;
    if(remote)app=std::make_unique<QCoreApplication>(argc,argv);
    else app=std::make_unique<QApplication>(argc,argv);
    app->setApplicationName("midiplusplus");app->setOrganizationDomain("midiplusplus.local");
    QString runtime=qEnvironmentVariable("XDG_RUNTIME_DIR");
    if(runtime.isEmpty())throw std::runtime_error("XDG_RUNTIME_DIR required");
    auto socket=runtime+"/midiplusplus.sock";
    if(remote){
        if(argc!=3)return 2;
        QLocalSocket client;client.connectToServer(socket);
        if(!client.waitForConnected(1000))return 1;
        client.write(QByteArray(argv[2])+"\n");
        if(!client.waitForBytesWritten(1000)||!client.waitForReadyRead(2000))return 1;
        return client.readAll()=="ok\n"?0:2;
    }
    QLockFile lock(runtime+"/midiplusplus.lock");
    if(!lock.tryLock())throw std::runtime_error("Another MIDI++ instance is running");
    QLocalServer server;server.setSocketOptions(QLocalServer::UserAccessOption);QLocalServer::removeServer(socket);
    if(!server.listen(socket))throw std::runtime_error(server.errorString().toStdString());
    Window window;
    QObject::connect(&server,&QLocalServer::newConnection,[&]{
        while(auto* client=server.nextPendingConnection()){
            client->setReadBufferSize(128);
            QObject::connect(client,&QLocalSocket::disconnected,client,&QObject::deleteLater);
            auto read=[&,client]{if(client->canReadLine()){
                client->write(window.control(QString::fromLatin1(client->readLine().trimmed()))?"ok\n":"invalid\n");
                client->disconnectFromServer();
            }};
            QObject::connect(client,&QLocalSocket::readyRead,client,read);read();
        }
    });
    std::signal(SIGTERM,terminate_handler);std::signal(SIGINT,terminate_handler);
    window.add(app->arguments().mid(1));window.show();
    return app->exec();
} catch(const std::exception& e){qCritical("%s",e.what());return 1;}
