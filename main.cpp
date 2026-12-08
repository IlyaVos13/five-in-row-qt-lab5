#include <QtWidgets>
#include "ui_settings.h"
#include "ui_statistics.h"
#include "records.h"
#include "model.h"

class Window : public QWidget {
    Board board;
    QTableWidget *grid;
    QLabel *status;
    QElapsedTimer clock;
    bool started=false;
    void reset(int n) {
        board=Board(n); started=false;
        grid->clearContents(); grid->setRowCount(n); grid->setColumnCount(n);
        status->setText("Ход X");
    }
    void play(int r,int c) {
        int player=board.turn();
        if(!board.move(r,c)) return;
        if(!started) { clock.start(); started=true; }
        QString symbol=player==1?"X":"O";
        auto cell=new QTableWidgetItem(symbol); cell->setTextAlignment(Qt::AlignCenter);
        grid->setItem(r,c,cell);
        if(!board.result()) {status->setText(board.turn()==1?"Ход X":"Ход O"); return;}
        if(board.result()==3) {status->setText("Ничья"); return;}
        status->setText("Победил "+symbol);
        int n=board.size(); auto group=n<=13?"easy":n<=17?"normal":"hard";
        QString err;
        if(!Records::add(Records::defaultPath(),group,int(qMin<qint64>(clock.elapsed()/1000,2147483647)),err))
            QMessageBox::warning(this,"Ошибка сохранения",err);
    }
    bool replaceGame() {
        return !started || board.result() || QMessageBox::question(this,"Новая игра","Начать заново?")==QMessageBox::Yes;
    }
    void settings() {
        QDialog d(this); Ui::Settings ui; ui.setupUi(&d);
        ui.sizeEdit->setValidator(new QIntValidator(10,20,&d));
        ui.sizeEdit->setText(QString::number(board.size()));
        connect(ui.buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
        connect(ui.buttons,&QDialogButtonBox::accepted,&d,[&]{
            if(!ui.sizeEdit->hasAcceptableInput()) {QMessageBox::warning(&d,"Ошибка","Введите целое число от 10 до 20.");return;}
            int n=ui.sizeEdit->text().toInt();
            if(n!=board.size()) {
                if(!replaceGame()) return;
                QSettings().setValue("size",n); reset(n);
            }
            d.accept();
        }); d.exec();
    }
    void statistics() {
        QJsonObject obj=Records::empty(); QString err;
        auto path=Records::defaultPath();
        if(QFile::exists(path) && !Records::read(path,obj,err)) {QMessageBox::warning(this,"Ошибка",err);return;}
        QDialog d(this); Ui::Statistics ui; ui.setupUi(&d); Records::showRows(ui.table,obj);
        connect(ui.closeButton,&QPushButton::clicked,&d,&QDialog::accept);
        d.resize(530,300); d.exec();
    }
public:
    Window():board(10) {
        setWindowTitle("Пять в ряд"); auto layout=new QVBoxLayout(this); auto bar=new QHBoxLayout;
        layout->addLayout(bar); auto newGame=new QPushButton("Новая игра"); auto options=new QPushButton("Настройки");
        auto stats=new QPushButton("Статистика"); for(auto b:{newGame,options,stats}) bar->addWidget(b);
        status=new QLabel; layout->addWidget(status); grid=new QTableWidget; layout->addWidget(grid);
        grid->horizontalHeader()->hide(); grid->verticalHeader()->hide();
        grid->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        grid->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        grid->setEditTriggers(QAbstractItemView::NoEditTriggers);
        connect(grid,&QTableWidget::cellClicked,this,&Window::play);
        connect(newGame,&QPushButton::clicked,this,[this]{if(replaceGame()) reset(board.size());});
        connect(options,&QPushButton::clicked,this,&Window::settings);
        connect(stats,&QPushButton::clicked,this,&Window::statistics);
        resize(660,700); reset(qBound(10,QSettings().value("size",10).toInt(),20));
    }
};
int main(int argc,char **argv) {
    QApplication app(argc,argv); app.setOrganizationName("IKIT"); app.setApplicationName("FiveInRow");
    Window w; w.show(); return app.exec();
}
