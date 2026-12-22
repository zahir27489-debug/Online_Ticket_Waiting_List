#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QDialog>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlError>
#include <QFileInfo>
#include <QDir>
#include <QFrame>
#include <QButtonGroup>
#include <QAbstractItemView>
#include <QStatusBar>
#include <QRegularExpression>

class TicketStore {
public:
    bool open() {
        const QString path = QDir(QCoreApplication::applicationDirPath()).filePath("ticketflow.db");
        db = QSqlDatabase::addDatabase("QSQLITE");
        db.setDatabaseName(path);
        if (!db.open()) return false;
        QSqlQuery q;
        return q.exec("CREATE TABLE IF NOT EXISTS customers (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL, phone TEXT, event TEXT NOT NULL, status TEXT NOT NULL, created_at TEXT NOT NULL)")
            && q.exec("CREATE TABLE IF NOT EXISTS settings (key TEXT PRIMARY KEY, value TEXT NOT NULL)")
            && ensureSetting("capacity", "50");
    }
    bool ensureSetting(const QString &key, const QString &value) {
        QSqlQuery q; q.prepare("INSERT OR IGNORE INTO settings(key,value) VALUES(?,?)"); q.addBindValue(key); q.addBindValue(value); return q.exec();
    }
    int capacity() const { QSqlQuery q("SELECT value FROM settings WHERE key='capacity'"); return q.next() ? q.value(0).toInt() : 50; }
    bool setCapacity(int n) { QSqlQuery q; q.prepare("INSERT OR REPLACE INTO settings(key,value) VALUES('capacity',?)"); q.addBindValue(n); return q.exec(); }
    int bookedCount() const { QSqlQuery q("SELECT COUNT(*) FROM customers WHERE status='Booked'"); return q.next() ? q.value(0).toInt() : 0; }
    int waitingCount() const { QSqlQuery q("SELECT COUNT(*) FROM customers WHERE status='Waiting'"); return q.next() ? q.value(0).toInt() : 0; }
    int available() const { return qMax(0, capacity() - bookedCount()); }
    bool addCustomer(const QString &name, const QString &phone, const QString &event, QString &status) {
        status = available() > 0 ? "Booked" : "Waiting";
        QSqlQuery q; q.prepare("INSERT INTO customers(name,phone,event,status,created_at) VALUES(?,?,?,?,?)");
        q.addBindValue(name.trimmed()); q.addBindValue(phone.trimmed()); q.addBindValue(event.trimmed()); q.addBindValue(status); q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate)); return q.exec();
    }
    bool cancel(int id) {
        QSqlQuery q; q.prepare("DELETE FROM customers WHERE id=? AND status='Booked'"); q.addBindValue(id);
        if (!q.exec() || q.numRowsAffected() == 0) return false;
        promoteNext(); return true;
    }
    bool removeWaiting(int id) { QSqlQuery q; q.prepare("DELETE FROM customers WHERE id=? AND status='Waiting'"); q.addBindValue(id); return q.exec() && q.numRowsAffected() > 0; }
    void promoteNext() {
        if (available() <= 0) return;
        QSqlQuery q("SELECT id FROM customers WHERE status='Waiting' ORDER BY id ASC LIMIT 1");
        if (q.next()) { QSqlQuery u; u.prepare("UPDATE customers SET status='Booked' WHERE id=?"); u.addBindValue(q.value(0)); u.exec(); }
    }
    QSqlDatabase db;
};

static QString styleSheet() {
    return R"(
    * { font-family: 'Segoe UI', Arial; }
    QMainWindow, QWidget#central { background: #f3f6fc; color: #26344d; }
    QWidget#sidebar { background: #263b67; }
    QLabel#brand { color: white; font-size: 21px; font-weight: 800; padding: 10px 4px 18px; }
    QLabel#sideHint { color: #c8d8f5; font-size: 10px; font-weight: 800; padding: 8px 8px 5px; }
    QPushButton#nav { text-align: left; color: #e2eaf8; background: transparent; border: 0; border-radius: 9px; padding: 12px; font-size: 13px; font-weight: 600; }
    QPushButton#nav:hover { background: #3a5488; }
    QPushButton#nav:checked { background: #4e79c8; color: white; font-weight: 800; border-left: 4px solid #ffc857; }
    QLabel#pageTitle { font-size: 26px; font-weight: 850; color: #263b67; }
    QLabel#muted { color: #74819a; font-size: 12px; }
    QLabel#topBrand { color: #263b67; font-size: 16px; font-weight: 900; }
    QLabel#topTag { color: #347f9b; font-size: 12px; font-weight: 850; }
    QFrame#card { background: white; border: 1px solid #e0e7f2; border-radius: 14px; }
    QLabel#metric { font-size: 31px; font-weight: 900; color: #263b67; padding-top: 4px; }
    QLabel#metricLabel { color: #64738d; font-size: 11px; font-weight: 800; }
    QPushButton#primary { background: #4776c7; color: white; border: 0; border-radius: 9px; padding: 11px 16px; font-weight: 800; }
    QPushButton#primary:hover { background: #345fae; }
    QPushButton#secondary { background: #e6f3fa; color: #26708e; border: 1px solid #c9e5f0; border-radius: 9px; padding: 10px 14px; font-weight: 750; }
    QPushButton#secondary:hover { background: #d7edf6; }
    QPushButton#danger { background: #fff0ed; color: #bd5949; border: 1px solid #f4d4cc; border-radius: 8px; padding: 8px 11px; font-weight: 700; }
    QLineEdit, QComboBox, QSpinBox { background: white; color: #26344d; border: 1px solid #d6dfed; border-radius: 8px; padding: 10px; min-height: 18px; }
    QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border: 2px solid #6c93d6; }
    QTableWidget { background: white; border: 1px solid #dfe7f2; border-radius: 11px; gridline-color: #edf1f7; selection-background-color: #e5efff; selection-color: #26344d; alternate-background-color: #f7faff; }
    QHeaderView::section { background: #e6eefb; color: #40577e; border: 0; border-bottom: 2px solid #cbdcf5; padding: 11px; font-size: 10px; font-weight: 850; }
    QTableWidget::item { padding: 8px; }
    QStatusBar { background: white; color: #74819a; border-top: 1px solid #dfe7f2; padding: 4px; }
    QScrollBar:vertical { background: #f3f6fc; width: 9px; margin: 2px; }
    QScrollBar::handle:vertical { background: #b9cbe6; border-radius: 4px; min-height: 24px; }
    QDialog { background: #f7f9fd; }
    )";
}

class AddDialog : public QDialog {
public:
    QLineEdit *name, *phone; QComboBox *event;
    AddDialog(QWidget *parent=nullptr) : QDialog(parent) {
        setWindowTitle("Add customer"); setModal(true); setMinimumWidth(370);
        auto *layout = new QVBoxLayout(this); auto *title = new QLabel("Customer details"); title->setStyleSheet("font-size:19px;font-weight:800;color:#17243a"); layout->addWidget(title);
        auto *form = new QFormLayout; name = new QLineEdit; name->setPlaceholderText("Enter full name"); phone = new QLineEdit; phone->setPlaceholderText("Optional phone number"); event = new QComboBox; event->setEditable(true); event->addItems({"General Admission", "Concert", "Sports Event", "Conference", "Bus Ticket", "Other"});
        form->addRow("Customer name", name); form->addRow("Phone", phone); form->addRow("Event", event); layout->addLayout(form);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel | QDialogButtonBox::Save); buttons->button(QDialogButtonBox::Save)->setText("Add customer"); buttons->button(QDialogButtonBox::Save)->setObjectName("primary"); layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, [this]{ if(name->text().trimmed().isEmpty()){ QMessageBox::warning(this,"Missing name","Please enter the customer's name."); return;} accept(); });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }
};

class MainWindow : public QMainWindow {
    TicketStore store; QStackedWidget *pages; QTableWidget *allTable, *waitingTable, *bookingTable; QLineEdit *searchBox; QSpinBox *capacityBox; QLabel *totalVal, *bookedVal, *waitingVal, *availableVal; QButtonGroup *navGroup;
public:
    MainWindow() {
        setWindowTitle("Online Ticket Waiting List"); resize(1240, 800); setMinimumSize(950, 650);
        if (!store.open()) QMessageBox::critical(this,"Database error","Could not open the local database. Check that the app folder is writable.");
        auto *central = new QWidget; central->setObjectName("central"); setCentralWidget(central); auto *root = new QHBoxLayout(central); root->setContentsMargins(0,0,0,0); root->setSpacing(0);
        auto *side = new QWidget; side->setObjectName("sidebar"); side->setFixedWidth(225); auto *sl = new QVBoxLayout(side); sl->setContentsMargins(16,22,16,18); sl->setSpacing(7);
        auto *brand = new QLabel("✦  SUDAIS"); brand->setObjectName("brand"); sl->addWidget(brand); auto *hint = new QLabel("ONLINE TICKET WAITING LIST"); hint->setObjectName("sideHint"); sl->addWidget(hint);
        pages = new QStackedWidget; navGroup = new QButtonGroup(this); navGroup->setExclusive(true);
        const QStringList names={"Dashboard","Book a ticket","Waiting list","Customers","Settings"}; const QStringList icons={"▦","＋","☷","♙","⚙"};
        for(int i=0;i<names.size();++i){ auto *b=new QPushButton(icons[i]+"   "+names[i]); b->setObjectName("nav"); b->setCheckable(true); b->setCursor(Qt::PointingHandCursor); navGroup->addButton(b,i); sl->addWidget(b); connect(b,&QPushButton::clicked,this,[this,i]{pages->setCurrentIndex(i); refresh();}); if(i==0)b->setChecked(true); }
        sl->addStretch(); auto *foot=new QLabel("SIMPLE TICKETING\nMANAGEMENT"); foot->setStyleSheet("color:#7f91af;font-size:10px;font-weight:700;padding:8px;"); sl->addWidget(foot);
        root->addWidget(side); auto *content = new QWidget; auto *cl = new QVBoxLayout(content); cl->setContentsMargins(30,25,30,20); cl->setSpacing(18); pages->addWidget(makeDashboard()); pages->addWidget(makeBooking()); pages->addWidget(makeWaiting()); pages->addWidget(makeCustomers()); pages->addWidget(makeSettings()); auto *topbar = new QWidget; auto *topLayout = new QHBoxLayout(topbar);
        topLayout->setContentsMargins(0,0,0,4);
        auto *topName = new QLabel("CREATOR: SUDAIS KHAN"); topName->setObjectName("topBrand");
        auto *topTag = new QLabel("ONLINE TICKET WAITING LIST"); topTag->setObjectName("topTag");
        topLayout->addWidget(topName); topLayout->addStretch(); topLayout->addWidget(topTag);
        cl->addWidget(topbar); cl->addWidget(pages); root->addWidget(content,1);
        statusBar()->showMessage("Online Ticket Waiting List is ready  •  Powered by SUDAIS"); setStyleSheet(styleSheet()); refresh();
    }
private:
    QLabel *heading(const QString &title,const QString &sub){ auto *w=new QWidget; auto *l=new QVBoxLayout(w); l->setContentsMargins(0,0,0,0); l->setSpacing(4); auto *t=new QLabel(title);t->setObjectName("pageTitle");auto *s=new QLabel(sub);s->setObjectName("muted");l->addWidget(t);l->addWidget(s);return t; }
    QWidget *pageBase(const QString &title,const QString &sub,QVBoxLayout **out){ auto *w=new QWidget;auto *l=new QVBoxLayout(w);l->setContentsMargins(0,0,0,0);l->setSpacing(17);auto *h=new QWidget;auto *hl=new QVBoxLayout(h);hl->setContentsMargins(0,0,0,0);hl->setSpacing(4);auto *t=new QLabel(title);t->setObjectName("pageTitle");auto *s=new QLabel(sub);s->setObjectName("muted");hl->addWidget(t);hl->addWidget(s);l->addWidget(h);*out=l;return w; }
    QFrame *metricCard(const QString &label,const QString &icon,const QString &accent,QLabel **value) {
        auto *f = new QFrame;
        f->setObjectName("card");
        QString pale = "#e6faff";
        if (accent == "#2864d7") pale = "#eaf1ff";
        else if (accent == "#16a36a") pale = "#e8fff4";
        else if (accent == "#d58b20") pale = "#fff6df";
        const QString cardStyle = QString(
            "QFrame#card { background: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 white, stop:1 %1); "
            "border: 1px solid %2; border-top: 5px solid %2; border-radius: 18px; }")
            .arg(pale, accent);
        f->setStyleSheet(cardStyle);
        auto *l = new QVBoxLayout(f);
        l->setContentsMargins(18,17,18,17);
        auto *top = new QHBoxLayout;
        auto *lab = new QLabel(label);
        lab->setObjectName("metricLabel");
        auto *ic = new QLabel(icon);
        ic->setStyleSheet(QString("color:%1;font-size:19px;font-weight:800;").arg(accent));
        top->addWidget(lab);
        top->addStretch();
        top->addWidget(ic);
        l->addLayout(top);
        *value = new QLabel("0");
        (*value)->setObjectName("metric");
        l->addWidget(*value);
        return f;
    }
    QTableWidget *table(const QStringList &headers){auto *t=new QTableWidget(0,headers.size());t->setHorizontalHeaderLabels(headers);t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);t->verticalHeader()->setVisible(false);t->setEditTriggers(QAbstractItemView::NoEditTriggers);t->setSelectionBehavior(QAbstractItemView::SelectRows);t->setSelectionMode(QAbstractItemView::SingleSelection);t->setAlternatingRowColors(false);t->setMinimumHeight(250);return t;}
    QWidget *makeDashboard(){QVBoxLayout *l;auto *w=pageBase("Dashboard","A quick look at your ticket activity",&l);
        auto *hero=new QFrame;hero->setStyleSheet("QFrame { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #32106f, stop:0.55 #6841d9, stop:1 #168bd2); border-radius: 20px; }");
        auto *heroLayout=new QVBoxLayout(hero);heroLayout->setContentsMargins(22,17,22,17);
        auto *welcome=new QLabel("WELCOME TO ONLINE TICKET WAITING LIST  ✦");welcome->setStyleSheet("color:white;font-size:17px;font-weight:950;");
        auto *welcomeSub=new QLabel("Manage bookings, track the queue and serve customers in the right order.");welcomeSub->setStyleSheet("color:#eee8ff;font-size:12px;font-weight:600;");
        heroLayout->addWidget(welcome);heroLayout->addWidget(welcomeSub);l->addWidget(hero);
        auto *grid=new QGridLayout;grid->setSpacing(13);grid->addWidget(metricCard("TOTAL CUSTOMERS","◎","#2864d7",&totalVal),0,0);grid->addWidget(metricCard("BOOKED TICKETS","✓","#16a36a",&bookedVal),0,1);grid->addWidget(metricCard("WAITING CUSTOMERS","☷","#d58b20",&waitingVal),0,2);grid->addWidget(metricCard("AVAILABLE TICKETS","▣","#1596b5",&availableVal),0,3);l->addLayout(grid);
        auto *row=new QHBoxLayout;auto *recent=new QVBoxLayout;auto *rt=new QLabel("✦  Recent customers");rt->setStyleSheet("font-size:17px;font-weight:900;color:#321477;padding:5px;");recent->addWidget(rt);allTable=table({"ID","CUSTOMER","EVENT","STATUS"});allTable->setMinimumHeight(310);recent->addWidget(allTable);row->addLayout(recent,1);
        auto *actions=new QVBoxLayout;auto *at=new QLabel("⚡  Quick actions");at->setStyleSheet("font-size:17px;font-weight:900;color:#321477;padding:5px;");actions->addWidget(at);auto *add= new QPushButton("＋   Add a customer");add->setObjectName("primary");auto *view=new QPushButton("☷   View waiting list");view->setObjectName("secondary");auto *book=new QPushButton("▣   Manage bookings");book->setObjectName("secondary");actions->addWidget(add);actions->addWidget(view);actions->addWidget(book);actions->addStretch();row->addLayout(actions);l->addLayout(row,1);connect(add,&QPushButton::clicked,this,[this]{addCustomer();});connect(view,&QPushButton::clicked,this,[this]{pages->setCurrentIndex(2);navGroup->button(2)->setChecked(true);refresh();});connect(book,&QPushButton::clicked,this,[this]{pages->setCurrentIndex(3);navGroup->button(3)->setChecked(true);refresh();});return w;}
    QWidget *makeBooking(){QVBoxLayout *l;auto *w=pageBase("Book a ticket","Add a customer. The app assigns a ticket or places them in the queue.",&l);auto *card=new QFrame;card->setObjectName("card");auto *v=new QVBoxLayout(card);v->setContentsMargins(22,22,22,22);auto *title=new QLabel("New customer");title->setStyleSheet("font-size:17px;font-weight:800");v->addWidget(title);auto *desc=new QLabel("Customers are served in the order they join the waiting list (FIFO).");desc->setObjectName("muted");v->addWidget(desc);auto *b=new QPushButton("＋   Add customer and check ticket");b->setObjectName("primary");b->setMaximumWidth(290);v->addWidget(b);v->addStretch();l->addWidget(card);l->addStretch();connect(b,&QPushButton::clicked,this,[this]{addCustomer();});return w;}
    QWidget *makeWaiting(){QVBoxLayout *l;auto *w=pageBase("Waiting list","Customers waiting for the next available ticket, in FIFO order.",&l);auto *info=new QLabel("When a booked ticket is cancelled, the first person in this list is promoted automatically.");info->setObjectName("muted");l->addWidget(info);waitingTable=table({"POSITION","CUSTOMER","PHONE","EVENT","JOINED"});l->addWidget(waitingTable,1);auto *r=new QHBoxLayout;auto *remove=new QPushButton("Remove selected from queue");remove->setObjectName("danger");r->addWidget(remove);r->addStretch();l->addLayout(r);connect(remove,&QPushButton::clicked,this,[this]{int row=waitingTable->currentRow();if(row<0)return;int id=waitingTable->item(row,0)->data(Qt::UserRole).toInt();if(store.removeWaiting(id))refresh();});return w;}
    QWidget *makeCustomers(){QVBoxLayout *l;auto *w=pageBase("Customers & bookings","Search customers and manage booked tickets.",&l);auto *r=new QHBoxLayout;searchBox=new QLineEdit;searchBox->setPlaceholderText("Search by name, phone or event...");auto *add=new QPushButton("＋  Add customer");add->setObjectName("primary");r->addWidget(searchBox,1);r->addWidget(add);l->addLayout(r);bookingTable=table({"ID","CUSTOMER","PHONE","EVENT","STATUS","ACTION"});l->addWidget(bookingTable,1);connect(add,&QPushButton::clicked,this,[this]{addCustomer();});connect(searchBox,&QLineEdit::textChanged,this,[this]{fillCustomers();});return w;}
    QWidget *makeSettings(){QVBoxLayout *l;auto *w=pageBase("Settings","Set the number of tickets available for your event.",&l);auto *card=new QFrame;card->setObjectName("card");auto *v=new QVBoxLayout(card);v->setContentsMargins(22,22,22,22);auto *t=new QLabel("Ticket capacity");t->setStyleSheet("font-size:17px;font-weight:800");v->addWidget(t);auto *d=new QLabel("This is the total number of tickets that can be booked. Existing bookings are kept if you lower the limit.");d->setObjectName("muted");d->setWordWrap(true);v->addWidget(d);capacityBox=new QSpinBox;capacityBox->setRange(1,100000);capacityBox->setValue(50);capacityBox->setMaximumWidth(180);v->addWidget(capacityBox);auto *save=new QPushButton("Save capacity");save->setObjectName("primary");save->setMaximumWidth(180);v->addWidget(save);v->addStretch();l->addWidget(card);l->addStretch();connect(save,&QPushButton::clicked,this,[this]{if(store.setCapacity(capacityBox->value())){while(store.available()>0&&store.waitingCount()>0)store.promoteNext();refresh();QMessageBox::information(this,"Saved","Ticket capacity has been updated.");}});return w;}
    void addCustomer(){AddDialog d(this);if(d.exec()!=QDialog::Accepted)return;QString status;if(!store.addCustomer(d.name->text(),d.phone->text(),d.event->currentText(),status)){QMessageBox::critical(this,"Could not save","The customer could not be added to the database.");return;}refresh();QMessageBox::information(this,"Customer added",status=="Booked"?"Ticket booked successfully!":"All tickets are booked. Customer added to the waiting list.");}
    void fillSimple(QTableWidget *t,const QString &sql,bool waiting=false){t->setRowCount(0);QSqlQuery q(sql);int row=0;while(q.next()){t->insertRow(row);for(int c=0;c<q.record().count();++c){auto *it=new QTableWidgetItem(q.value(c).toString());if(c==0){it->setData(Qt::UserRole,q.value(0));it->setTextAlignment(Qt::AlignCenter);}t->setItem(row,c,it);}if(waiting&&t->columnCount()>0)t->item(row,0)->setText(QString::number(row+1));++row;}}
    void fillCustomers(){if(!bookingTable)return;bookingTable->setRowCount(0);QSqlQuery q;QString term=searchBox?searchBox->text().trimmed():"";q.prepare("SELECT id,name,phone,event,status FROM customers WHERE name LIKE ? OR phone LIKE ? OR event LIKE ? ORDER BY id DESC");QString like="%"+term+"%";q.addBindValue(like);q.addBindValue(like);q.addBindValue(like);if(!q.exec())return;int row=0;while(q.next()){bookingTable->insertRow(row);for(int c=0;c<5;++c){auto *it=new QTableWidgetItem(q.value(c).toString());if(c==0)it->setData(Qt::UserRole,q.value(0));bookingTable->setItem(row,c,it);}auto *action=new QWidget;auto *hl=new QHBoxLayout(action);hl->setContentsMargins(4,2,4,2);auto *cancel=new QPushButton(q.value(4).toString()=="Booked"?"Cancel ticket":"Remove");cancel->setObjectName("danger");hl->addWidget(cancel);bookingTable->setCellWidget(row,5,action);int id=q.value(0).toInt();QString status=q.value(4).toString();connect(cancel,&QPushButton::clicked,this,[this,id,status]{bool ok=status=="Booked"?store.cancel(id):store.removeWaiting(id);if(ok){refresh();statusBar()->showMessage(status=="Booked"?"Ticket cancelled. Next waiting customer was promoted if possible.":"Waiting request removed.",5000);}else QMessageBox::warning(this,"Not changed","This record could not be changed.");});++row;}}
    void refresh(){if(!store.db.isOpen())return;if(totalVal)totalVal->setText(QString::number(store.bookedCount()+store.waitingCount()));if(bookedVal)bookedVal->setText(QString::number(store.bookedCount()));if(waitingVal)waitingVal->setText(QString::number(store.waitingCount()));if(availableVal)availableVal->setText(QString::number(store.available()));if(capacityBox)capacityBox->setValue(store.capacity());if(allTable)fillSimple(allTable,"SELECT id,name,event,status FROM customers ORDER BY id DESC LIMIT 8");if(waitingTable){waitingTable->setRowCount(0);QSqlQuery q("SELECT id,name,phone,event,created_at FROM customers WHERE status='Waiting' ORDER BY id ASC");int row=0;while(q.next()){waitingTable->insertRow(row);QStringList vals={QString::number(row+1),q.value(1).toString(),q.value(2).toString(),q.value(3).toString(),q.value(4).toString()};for(int c=0;c<vals.size();++c){auto *it=new QTableWidgetItem(vals[c]);if(c==0)it->setData(Qt::UserRole,q.value(0));waitingTable->setItem(row,c,it);}++row;}}if(bookingTable)fillCustomers();}
};

int main(int argc,char *argv[]){QApplication app(argc,argv);app.setApplicationName("Online Ticket Waiting List");app.setOrganizationName("SUDAIS");MainWindow w;w.show();return app.exec();}
