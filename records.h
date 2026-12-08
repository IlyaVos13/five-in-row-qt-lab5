#pragma once
#include <QtCore>
#include <QTableWidget>
#include <algorithm>
#include <cmath>

namespace Records {
inline QStringList keys() { return {"easy","normal","hard"}; }
inline QString defaultPath() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/records.json";
}
inline QJsonObject empty() {
    QJsonObject lists;
    for (const auto &key : keys()) lists[key]=QJsonArray{};
    return {{"version",1},{"records",lists}};
}
inline bool before(const QJsonObject &a,const QJsonObject &b) {
    if (a["timeSeconds"]!=b["timeSeconds"]) return a["timeSeconds"].toDouble()<b["timeSeconds"].toDouble();
    return a["finishedAt"].toString()<b["finishedAt"].toString();
}
inline bool read(const QString &path,QJsonObject &out,QString &error) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) { error=f.errorString(); return false; }
    QJsonParseError parse;
    auto doc=QJsonDocument::fromJson(f.readAll(),&parse);
    error="Некорректный формат файла рекордов.";
    if(parse.error || !doc.isObject()) return false;
    auto obj=doc.object();
    if(obj["version"]!=QJsonValue(1) || !obj["records"].isObject()) return false;
    auto groups=obj["records"].toObject();
    for(const auto &key:keys()) {
        auto items=groups[key].toArray();
        if(!groups[key].isArray() || items.size()>10) return false;
        QJsonObject previous;
        for(auto item:items) {
            auto row=item.toObject();
            double sec=row["timeSeconds"].toDouble(-1);
            QString stamp=row["finishedAt"].toString();
            auto date=QDateTime::fromString(stamp,Qt::ISODate);
            if(sec<0 || sec>2147483647 || sec!=std::floor(sec) || !date.isValid() ||
               date.toUTC().toString("yyyy-MM-dd'T'HH:mm:ss'Z'")!=stamp ||
               (!previous.isEmpty() && before(row,previous))) return false;
            previous=row;
        }
    }
    out=obj; return true;
}
inline bool write(const QString &path,const QJsonObject &obj,QString &error) {
    if(!QDir().mkpath(QFileInfo(path).absolutePath())) { error="Не удалось создать каталог."; return false; }
    QSaveFile f(path);
    auto bytes=QJsonDocument(obj).toJson();
    if(!f.open(QIODevice::WriteOnly) || f.write(bytes)!=bytes.size() || !f.commit()) {
        error=f.errorString(); return false;
    }
    return true;
}
inline bool add(const QString &path,const QString &key,int seconds,QString &err) {
    QJsonObject obj=empty();
    if(QFile::exists(path) && !read(path,obj,err)) return false;
    auto groups=obj["records"].toObject();
    auto list=groups[key].toArray();
    QJsonObject row{{"timeSeconds",seconds},{"finishedAt",QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}};
    int pos=0;
    while(pos<list.size() && !before(row,list[pos].toObject())) ++pos;
    if(pos==10) return true;
    list.insert(pos,row);
    if(list.size()>10) list.removeLast();
    groups[key]=list; obj["records"]=groups; return write(path,obj,err);
}
inline void showRows(QTableWidget *table,const QJsonObject &obj) {
    table->setColumnCount(4); table->setHorizontalHeaderLabels({"Уровень","Место","Секунды","Дата (UTC)"});
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    for(const auto &key:keys()) {
        int rank=0;
        for(auto value:obj["records"].toObject()[key].toArray()) {
            auto row=value.toObject();
            QStringList cells{key,QString::number(++rank),QString::number(row["timeSeconds"].toInt()),row["finishedAt"].toString()};
            int r=table->rowCount(); table->insertRow(r);
            for(int c=0;c<4;++c) table->setItem(r,c,new QTableWidgetItem(cells[c]));
        }
    }
    table->resizeColumnsToContents();
}
}
