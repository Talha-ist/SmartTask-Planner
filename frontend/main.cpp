// SmartTask Planner: Qt Widgets front end. All authoritative data is in AppState.
#include "History.h"
#include "FileManager.h"
#include "PlannerViews.h"
#include "SearchingAlgorithms.h"
#include "SortingAlgorithms.h"
#include <QtWidgets>
#include <QIcon>
#include <QPixmap>
#include <QDebug>
#include <QPainter>
#include <QLockFile>
#include <QStandardPaths>
#include <QSettings>
#include <filesystem>
#include <functional>
#include <vector>
#include <memory>
#include <algorithm>
#include <stdexcept>

namespace {
QString qs(const std::string& s) { return QString::fromUtf8(s.data(), qsizetype(s.size())); }
std::string ss(const QString& s) { return s.toUtf8().toStdString(); }
std::filesystem::path pathOf(const QString& s) {
#ifdef _WIN32
    return std::filesystem::path(s.toStdWString());
#else
    return std::filesystem::path(ss(s));
#endif
}
std::string nowMinute() { return ss(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm")); }
QStringList priorities() { return {"Urgent", "High", "Medium", "Low"}; }
QColor priorityColor(Priority p) {
    const QColor colors[] = {QColor("#ff8295"), QColor("#ffc083"), QColor("#e9d58a"), QColor("#83dfb0")};
    return colors[static_cast<int>(p)];
}
QString plannerStyleSheet(const QString& accent) {
    return QString(R"QSS(
QWidget { color:#f1eef8; font-family:'Segoe UI'; font-size:14px; }
QMainWindow, QDialog, QWidget#canvas { background:#151419; }
QFrame#sidebar, QFrame#card { background:#211f28; border:1px solid #383441; border-radius:22px; }
QLabel#heading { font-size:30px; font-weight:700; }
QLabel#brand { font-size:24px; font-weight:700; color:%1; }
QLabel#muted { color:#b8b0c6; }
QLabel#section { font-size:18px; font-weight:600; }
QLabel#metric { font-size:31px; font-weight:700; color:%1; }
QPushButton { background:#302c3b; border:1px solid #484152; border-radius:16px; padding:9px 15px; min-height:17px; }
QPushButton:hover { background:#3d354d; border-color:%1; }
QPushButton:checked, QPushButton#primary { background:%1; color:#20182c; font-weight:600; border-color:%1; }
QPushButton:disabled { color:#827b8f; background:#27242e; }
QPushButton#nav { text-align:left; padding:7px 12px; min-height:16px; border-radius:14px; border:1px solid transparent; background:transparent; }
QPushButton#nav:hover { background:#332c41; }
QPushButton#nav:checked { color:#f5efff; background:#51416e; border-color:%1; }
QLineEdit,QTextEdit,QComboBox,QSpinBox,QDateEdit,QTimeEdit { background:#1a1820; border:1px solid #484252; border-radius:12px; padding:7px 10px; selection-background-color:#66518a; }
QLineEdit:focus,QTextEdit:focus,QComboBox:focus { border-color:%1; }
QComboBox QAbstractItemView { background:#27232e; color:#f1eef8; selection-background-color:#51416e; }
QTableWidget { background:#201e27; alternate-background-color:#25222d; border:1px solid #3b3546; border-radius:16px; gridline-color:transparent; selection-background-color:#4b3d65; selection-color:white; outline:0; }
QHeaderView::section { background:#302b3b; color:#d1c5e7; border:0; padding:10px; }
QHeaderView { background:#302b3b; }
QScrollArea { background:transparent; border:0; }
QScrollBar:vertical { background:#1a1820; width:11px; margin:3px; border-radius:5px; }
QScrollBar::handle:vertical { background:#625573; border-radius:4px; min-height:24px; }
QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical { height:0; }
QCalendarWidget QWidget { background:#25222d; }
QCalendarWidget QAbstractItemView { selection-background-color:#66518a; selection-color:white; border-radius:12px; }
QCalendarWidget QToolButton { color:#f1eef8; border-radius:10px; padding:5px; }
QCalendarWidget QToolButton:hover { background:#51416e; }
QCalendarWidget QMenu { background:#302b3b; }
QCheckBox { spacing:9px; padding:5px; }
QCheckBox::indicator { width:18px; height:18px; border:1px solid #625573; border-radius:9px; background:#2a2533; }
QCheckBox::indicator:checked { background:%1; border-color:%1; }
)QSS").arg(accent);
}
QLabel* label(const QString& text, const QString& role={}) {
    auto* l=new QLabel(text); l->setObjectName(role); l->setTextFormat(Qt::PlainText); l->setWordWrap(true); return l;
}
QPushButton* button(const QString& text, const std::function<void()>& fn, bool primary=false) {
    auto* b=new QPushButton(text); if(primary)b->setObjectName("primary");
    QObject::connect(b,&QPushButton::clicked,b,[fn]{fn();}); return b;
}
QFrame* card(QVBoxLayout*& layout) {
    auto* f=new QFrame; f->setObjectName("card"); layout=new QVBoxLayout(f);
    layout->setContentsMargins(18,16,18,16); layout->setSpacing(10); return f;
}
QTableWidget* table(const QStringList& headers) {
    auto* t=new QTableWidget(0,headers.size()); t->setHorizontalHeaderLabels(headers);
    t->verticalHeader()->hide(); t->verticalHeader()->setDefaultSectionSize(39);
    t->setShowGrid(false); t->setAlternatingRowColors(true);
    t->setSelectionBehavior(QAbstractItemView::SelectRows); t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers); t->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    t->horizontalHeader()->setStretchLastSection(true); t->setMinimumHeight(150); return t;
}
void row(QTableWidget* t,const QStringList& values) {
    int r=t->rowCount(); t->insertRow(r);
    for(int c=0;c<values.size();++c) t->setItem(r,c,new QTableWidgetItem(values[c]));
}
int selectedId(QTableWidget* t) { auto* item=t->item(t->currentRow(),0); return item?item->text().toInt():0; }
void selectId(QTableWidget* t,int id) {
    for(int i=0;i<t->rowCount();++i) if(t->item(i,0)->text().toInt()==id){t->selectRow(i);return;}
}
class ProgressRing:public QWidget {
    int percent=0; QColor color;
public:
    explicit ProgressRing(QColor c):color(c){setMinimumSize(160,145);}
    void setPercent(int p){percent=p;update();}
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        qreal d=qMin(width(),height())-24; QRectF r((width()-d)/2,(height()-d)/2,d,d);
        p.setPen(QPen(QColor("#494152"),12,Qt::SolidLine,Qt::RoundCap));p.drawEllipse(r);
        p.setPen(QPen(color,12,Qt::SolidLine,Qt::RoundCap));p.drawArc(r,90*16,-percent*360*16/100);
        p.setPen(QColor("#f1eef8")); QFont f=font();f.setPixelSize(27);f.setBold(true);p.setFont(f);
        p.drawText(r,Qt::AlignCenter,QString::number(percent)+"%");
    }
};
class PlannerWindow:public QMainWindow {
    AppState state; History history;
    QString dataDir, dataFile, backupFile; QSettings prefs;
    std::unique_ptr<QLockFile> lock;
    QWidget* pageHost=nullptr; QVBoxLayout* content=nullptr; QWidget* currentPage=nullptr;
    QLabel* status=nullptr; QLineEdit* globalSearch=nullptr; QButtonGroup* nav=nullptr;
    int page=0; bool dirty=false; QString lastMinute;
    QString accent="#b79bff";
    QTableWidget* taskTable=nullptr; QCalendarWidget* calendar=nullptr; QTableWidget* dayTable=nullptr;
    QLabel* matchLabel=nullptr; QComboBox *statusFilter=nullptr,*catFilter=nullptr,*priorityFilter=nullptr,*sortFilter=nullptr,*direction=nullptr;
    QLineEdit* search=nullptr; QString searchValue;
    QStringList notifications;
    enum Page { Dashboard, All, Today, Upcoming, PriorityView, Pending, Completed, Recurring, Calendar, Reminders, Categories, Dependencies, Settings, About };
    QStringList pages={"Dashboard","All Tasks","Today's Tasks","Upcoming Tasks","Priority Tasks","Pending Queue","Completed Tasks","Recurring Tasks","Calendar","Reminders","Categories","Dependencies","Settings","About"};
    QStringList subtitles={"Make space for what matters today.","Organize, search and manage your tasks.","Focus on your schedule today.","Unfinished tasks with future deadlines.","Prioritize urgent and important work.","Process pending tasks in arrival order.","Celebrate the work you have finished.","Build habits with daily schedules.","Plan your time, one day at a time.","Never miss a scheduled reminder.","Organize your workspace.","Manage prerequisites before completing tasks.","Make the planner yours.","A personal productivity workspace."};
    void message(const QString& s){status->setText(s);}
    void warning(const QString& s){QMessageBox::warning(this,"SmartTask",s);}
    QString titleFor(int id) const {const auto* t=state.tasks.find(id);return t?qs(t->getTitle()):QString("Missing task");}
    bool save(){std::string e;if(!FileManager::save(pathOf(dataFile),state,e)){dirty=true;message("Save failed: "+qs(e));return false;}dirty=false;return true;}
    template<class F> void change(const QString& name,F f,const QString& failure="Operation rejected. Check the selected task and its prerequisites.") {
        try { if(!history.perform(state,ss(name),f)){warning(failure);return;} dirty=true; bool ok=save(); refresh();message(ok?name+" — saved.":"Changes in memory; save failed. Use Settings > Save now."); }
        catch(const std::exception& e){warning(qs(e.what()));}
    }
    QComboBox* taskPicker(bool unfinished=false){auto* c=new QComboBox;state.tasks.forEach([&](const Task&t){if(!unfinished||t.getStatus()!=TaskStatus::Completed)c->addItem(QString("#%1 · %2").arg(t.getId()).arg(qs(t.getTitle())),t.getId());});return c;}
    int pickTask(const QString& title,bool unfinished=false){QDialog d(this);d.setWindowTitle(title);auto* l=new QVBoxLayout(&d);auto* c=taskPicker(unfinished);l->addWidget(c);auto* b=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);l->addWidget(b);connect(b,&QDialogButtonBox::accepted,&d,&QDialog::accept);connect(b,&QDialogButtonBox::rejected,&d,&QDialog::reject);if(c->count()==0){warning("No eligible tasks.");return 0;}return d.exec()==QDialog::Accepted?c->currentData().toInt():0;}
    void editTask(int id=0,QDate date=QDate::currentDate()) {
        const Task* old=id?state.tasks.find(id):nullptr;if(id&&!old){warning("Select a task first.");return;}
        // Copy values before opening a modal dialog: the scheduler can run in a nested event loop.
        QDialog d(this);d.setWindowTitle(id?"Edit task":"New task");d.resize(500,430);
        auto* l=new QVBoxLayout(&d);l->addWidget(label(id?"Edit your task":"Create a task","heading"));auto* f=new QFormLayout;l->addLayout(f);
        auto* title=new QLineEdit(old?qs(old->getTitle()):QString());title->setMaxLength(200);
        auto* desc=new QTextEdit;desc->setPlainText(old?qs(old->getDescription()):QString());desc->setMaximumHeight(100);
        auto* cat=new QComboBox;for(int i=0;i<state.categories.size();++i)cat->addItem(qs(state.categories.getCategory(i)));
        if(old)cat->setCurrentText(qs(old->getCategory()));
        auto* pr=new QComboBox;pr->addItems(priorities());pr->setCurrentIndex(old?int(old->getPriority()):qBound(0,prefs.value("priority",2).toInt(),3));
        auto* due=new QDateEdit(old?QDate::fromString(qs(old->getScheduledDate()),Qt::ISODate):date);due->setCalendarPopup(true);due->setDisplayFormat("yyyy-MM-dd");due->setDateRange(QDate(1,1,1),QDate(9999,12,31));due->setDate(old?QDate::fromString(qs(old->getScheduledDate()),Qt::ISODate):date);
        QTime def=QTime::fromString(prefs.value("time","23:59").toString(),"HH:mm");if(!def.isValid())def=QTime(23,59);
        auto* time=new QTimeEdit(old?QTime::fromString(qs(old->getDueTime()),"HH:mm"):def);time->setDisplayFormat("HH:mm");
        f->addRow("Title",title);f->addRow("Description",desc);f->addRow("Category",cat);f->addRow("Priority",pr);f->addRow("Due date",due);f->addRow("Due time",time);
        auto* bb=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);l->addWidget(bb);connect(bb,&QDialogButtonBox::rejected,&d,&QDialog::reject);
        connect(bb,&QDialogButtonBox::accepted,&d,[&]{
            if(title->text().trimmed().isEmpty()){QMessageBox::warning(&d,"Invalid title","Enter a task title.");return;}
            if(desc->toPlainText().size()>4000){QMessageBox::warning(&d,"Description","Use at most 4000 characters.");return;}
            bool duplicate=false;state.tasks.forEach([&](const Task&t){if(t.getId()!=id&&qs(t.getTitle()).trimmed().compare(title->text().trimmed(),Qt::CaseInsensitive)==0&&qs(t.getDescription())==desc->toPlainText()&&qs(t.getCategory())==cat->currentText()&&t.getPriority()==Priority(pr->currentIndex())&&qs(t.getScheduledDate())==due->date().toString(Qt::ISODate)&&qs(t.getDueTime())==time->time().toString("HH:mm"))duplicate=true;});
            if(duplicate){QMessageBox::warning(&d,"Duplicate task","An identical task already exists. Change its details.");return;}d.accept();});
        if(d.exec()!=QDialog::Accepted)return;
        auto a=ss(title->text().trimmed()),b=ss(desc->toPlainText()),c=ss(cat->currentText()),day=ss(due->date().toString(Qt::ISODate)),tm=ss(time->time().toString("HH:mm"));auto p=Priority(pr->currentIndex());
        if(state.categories.findCategory(c)<0){warning("Category no longer exists.");return;}
        change(id?"Task updated":"Task added",[&]{if(id){if(!state.tasks.updateTask(id,a,b,c,p))return false;state.tasks.setDeadline(id,day,tm);return true;}int created=state.createTask(a,b,c,p,day);if(!created)return false;state.tasks.setDeadline(created,day,tm);return true;});
    }
    void taskStatus(int id,TaskStatus st){if(!id){warning("Select a task first.");return;}change("Task status updated",[&]{return state.changeStatus(id,st)==AppState::StatusResult::Changed;},"Status unchanged, task missing, or blocked by dependencies.");}
    void eraseTask(int id){if(!id){warning("Select a task first.");return;}if(QMessageBox::question(this,"Delete task","Delete "+titleFor(id)+" and its linked schedules/reminders/dependencies?")!=QMessageBox::Yes)return;change("Task deleted",[&]{return state.deleteTask(id);});}
    void move(int where){bool ok=where==0?state.navigation.moveFirst():where==1?state.navigation.movePrevious():where==2?state.navigation.moveNext():state.navigation.moveLast();if(!ok){message("Reached the navigation boundary, or no tasks.");return;}int id=state.navigation.currentId(); searchValue.clear();showPage(All);selectId(taskTable,id);dirty=true;save();}
    void undoRedo(bool redo){bool ok=redo?history.redo(state):history.undo(state);if(!ok){message("No history available.");return;}dirty=true;bool saved=save();refresh();message(saved?"History restored and saved.":"History restored; save failed.");}
    QTableWidget* newTaskTable(){auto*t=table({"ID","Task title","Category","Priority","Status","Deadline","Completed"});t->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);connect(t,&QTableWidget::cellDoubleClicked,this,[this,t](int,int){int id=selectedId(t);if(id)editTask(id);});return t;}
    void addTaskRow(QTableWidget*t,const Task& a){row(t,{QString::number(a.getId()),qs(a.getTitle()),qs(a.getCategory()),qs(priorityToString(a.getPriority())),qs(statusToString(a.statusAt(nowMinute()))),qs(a.getDeadline()),qs(a.getCompletionDate())});int r=t->rowCount()-1;t->item(r,3)->setForeground(priorityColor(a.getPriority()));if(a.getStatus()==TaskStatus::Completed)t->item(r,4)->setForeground(QColor("#83dfb0"));else if(a.statusAt(nowMinute())==TaskStatus::Overdue)t->item(r,4)->setForeground(QColor("#ff8295"));}
    void fillTasks(){if(!taskTable)return;int selected=selectedId(taskTable);QSignalBlocker block(taskTable);taskTable->setRowCount(0);const auto today=currentLocalDate();auto q=search?search->text().trimmed():QString();bool numeric=false;int queryId=q.toInt(&numeric);
        std::vector<int> matches;
        if(!q.isEmpty()) {
            if(numeric) { if(const Task* t=state.tasks.find(queryId))matches.push_back(t->getId()); }
            else SearchingAlgorithms::searchTitle(state.tasks,ss(q),SearchingAlgorithms::TitleMode::Partial,[&](const Task&t){matches.push_back(t.getId());});
        }
        auto visit=[&](const Task&t){bool done=t.getStatus()==TaskStatus::Completed;auto d=t.getScheduledDate();if(page==Today&&d!=today)return;if(page==Upcoming&&(done||d<=today))return;if(page==PriorityView&&done)return;if(page==Completed&&!done)return;
            if(!q.isEmpty()&&std::find(matches.begin(),matches.end(),t.getId())==matches.end())return;
            if(statusFilter&&statusFilter->currentIndex()>0&&int(t.statusAt(nowMinute()))!=statusFilter->currentIndex()-1)return;
            if(catFilter&&catFilter->currentIndex()>0&&qs(t.getCategory())!=catFilter->currentText())return;
            if(priorityFilter && priorityFilter->currentIndex()>0 &&
               int(t.getPriority())!=priorityFilter->currentIndex()-1) {
                return;
            }
            addTaskRow(taskTable,t);
        };
        if(page==Pending)state.pending.forEach([&](int id){if(auto*t=state.tasks.find(id))visit(*t);});else {SortingAlgorithms view(state.tasks);auto key=SortingAlgorithms::Key::Deadline;bool desc=false;if(sortFilter){key=SortingAlgorithms::Key(sortFilter->currentIndex());desc=direction->currentIndex()==1;}else if(page==PriorityView)key=SortingAlgorithms::Key::Priority;else if(page==Dashboard){key=SortingAlgorithms::Key::Id;desc=true;}view.sort(SortingAlgorithms::Method::Merge,key,desc);for(size_t i=0;i<view.size();++i)visit(*view.at(i));}
        selectId(taskTable,selected);if(matchLabel)matchLabel->setText(QString("%1 matching tasks").arg(taskTable->rowCount()));}
    void taskActions(QVBoxLayout*l,QTableWidget*t){auto*r=new QHBoxLayout;l->addLayout(r);r->addWidget(button("New task",[this]{editTask();},true));r->addWidget(button("Edit",[this,t]{int id=selectedId(t);if(id)editTask(id);else warning("Select a task first.");}));r->addWidget(button("Delete",[this,t]{eraseTask(selectedId(t));}));r->addWidget(button("Start",[this,t]{taskStatus(selectedId(t),TaskStatus::InProgress);}));r->addWidget(button("Complete",[this,t]{taskStatus(selectedId(t),TaskStatus::Completed);}));r->addWidget(button("Reopen",[this,t]{taskStatus(selectedId(t),TaskStatus::Pending);}));r->addStretch();}
    void tasksPage(QVBoxLayout*l){if(page==All){auto*r=new QHBoxLayout;l->addLayout(r);search=new QLineEdit(searchValue);search->setPlaceholderText("Task ID or title");r->addWidget(search,2);statusFilter=new QComboBox;statusFilter->addItems({"All statuses","Pending","In Progress","Completed","Overdue"});r->addWidget(statusFilter);catFilter=new QComboBox;catFilter->addItem("All categories");for(int i=0;i<state.categories.size();++i)catFilter->addItem(qs(state.categories.getCategory(i)));r->addWidget(catFilter);}
        if(page==All||page==PriorityView){auto*r=new QHBoxLayout;l->addLayout(r);priorityFilter=new QComboBox;priorityFilter->addItem("All priorities");priorityFilter->addItems(priorities());r->addWidget(priorityFilter);sortFilter=new QComboBox;sortFilter->addItems({"ID","Title","Priority","Deadline","Creation date"});sortFilter->setCurrentIndex(page==PriorityView?2:3);r->addWidget(sortFilter);direction=new QComboBox;direction->addItems({"Ascending","Descending"});r->addWidget(direction);r->addStretch();}
        matchLabel=label("","muted");l->addWidget(matchLabel);taskTable=newTaskTable();l->addWidget(taskTable,1);connect(taskTable,&QTableWidget::itemSelectionChanged,this,[this]{int id=selectedId(taskTable);if(id&&id!=state.navigation.currentId()&&state.navigation.select(id))dirty=true;});taskActions(l,taskTable);
        auto*r=new QHBoxLayout;l->addLayout(r);for(int i=0;i<4;++i)r->addWidget(button(QStringList{"First","Previous","Next","Last"}[i],[this,i]{move(i);}));r->addWidget(button("Undo",[this]{undoRedo(false);}));r->addWidget(button("Redo",[this]{undoRedo(true);}));if(page==Pending)r->addWidget(button("Process FIFO",[this]{change("FIFO task completed",[&]{return state.processNext();});},true));if(page==PriorityView)r->addWidget(button("Process priority",[this]{change("Priority task completed",[&]{return state.processPriority();});},true));r->addStretch();
        if(search) {
            connect(search,&QLineEdit::textChanged,this,[this](const QString&s){searchValue=s;fillTasks();});
        }
        for(auto*c:{statusFilter,catFilter,priorityFilter,sortFilter,direction}) {
            if(c) {
                connect(c,&QComboBox::currentIndexChanged,this,[this](int){fillTasks();});
            }
        }
        fillTasks();
    }
    void dashboard(QVBoxLayout*l){auto s=PlannerViews::summarize(state,nowMinute());int today=0,upcoming=0;state.tasks.forEach([&](const Task&t){today+=t.getScheduledDate()==currentLocalDate();upcoming+=t.getStatus()!=TaskStatus::Completed&&t.getScheduledDate()>currentLocalDate();});auto*r=new QHBoxLayout;l->addLayout(r);QStringList names={"All tasks","Today","Upcoming","Completed"};int nums[]={s.total,today,upcoming,s.completed};for(int i=0;i<4;++i){QVBoxLayout*v;auto*f=card(v);v->addWidget(label(names[i],"muted"));v->addWidget(label(QString::number(nums[i]),"metric"));r->addWidget(f,1);}auto* middle=new QHBoxLayout;l->addLayout(middle);QVBoxLayout *v,*w;auto*f=card(v);v->addWidget(label("Today's schedule","section"));v->addWidget(label(QDate::currentDate().toString("dddd, d MMMM yyyy"),"muted"));SortingAlgorithms view(state.tasks);view.sort(SortingAlgorithms::Method::Merge,SortingAlgorithms::Key::Deadline);int n=0;for(size_t i=0;i<view.size()&&n<5;++i){auto*t=view.at(i);if(t->getScheduledDate()==currentLocalDate()&&t->getStatus()!=TaskStatus::Completed){v->addWidget(label(qs(t->getDueTime())+"   ·   "+qs(t->getTitle())));++n;}}if(!n)v->addWidget(label("No unfinished tasks due today.","muted"));v->addStretch();v->addWidget(button("Open today's tasks",[this]{showPage(Today);}));middle->addWidget(f,2);auto*g=card(w);w->addWidget(label("Task progress","section"));auto* ring=new ProgressRing(QColor(accent));ring->setPercent(int(s.completionPercent()+0.5));w->addWidget(ring);w->addWidget(label(QString("%1 completed · %2 remaining").arg(s.completed).arg(s.total-s.completed),"muted"));middle->addWidget(g,1);l->addWidget(label(QString("Overdue: %1     ·     In progress: %2     ·     Blocked: %3").arg(s.overdue).arg(s.inProgress).arg(s.blocked),"muted"));auto* bar=new QHBoxLayout;l->addLayout(bar);bar->addWidget(label("Recent tasks","section"));bar->addStretch();bar->addWidget(button("+ New task",[this]{editTask();},true));taskTable=newTaskTable();l->addWidget(taskTable,1);fillTasks();}
    void calendarPage(QVBoxLayout*l){auto*r=new QHBoxLayout;l->addLayout(r);calendar=new QCalendarWidget;calendar->setGridVisible(false);calendar->setMinimumDate(QDate(1,1,1));calendar->setMaximumDate(QDate(9999,12,31));r->addWidget(calendar,1);QVBoxLayout*v;auto*f=card(v);v->addWidget(label("Selected date","section"));dayTable=newTaskTable();v->addWidget(dayTable,1);v->addWidget(button("+ Task on this date",[this]{editTask(0,calendar->selectedDate());},true));v->addWidget(button("Go to today",[this]{calendar->setSelectedDate(QDate::currentDate());}));r->addWidget(f,2);connect(calendar,&QCalendarWidget::selectionChanged,this,[this]{fillCalendar();});connect(calendar,&QCalendarWidget::currentPageChanged,this,[this](int,int){fillCalendar();});fillCalendar();}
    void fillCalendar(){if(!calendar)return;calendar->setDateTextFormat(QDate(),QTextCharFormat());auto m=PlannerViews::calendar(state.tasks,calendar->yearShown(),calendar->monthShown());for(int i=0;i<m.days;++i)if(m.due[i]){QTextCharFormat f;f.setBackground(QColor("#51416e"));f.setForeground(QColor("#ffffff"));f.setFontWeight(QFont::Bold);calendar->setDateTextFormat(QDate(calendar->yearShown(),calendar->monthShown(),i+1),f);}dayTable->setRowCount(0);auto d=ss(calendar->selectedDate().toString(Qt::ISODate));SortingAlgorithms v(state.tasks);v.sort(SortingAlgorithms::Method::Merge,SortingAlgorithms::Key::Deadline);for(size_t i=0;i<v.size();++i)if(v.at(i)->getScheduledDate()==d)addTaskRow(dayTable,*v.at(i));}
    void recurringPage(QVBoxLayout*l){auto*t=table({"ID","Task","Repeat","Last processed","State"});state.recurring.forEach([&](const CircularLinkedList::Schedule&s){row(t,{QString::number(s.taskId),titleFor(s.taskId),"Daily",qs(s.lastGeneratedDate),s.paused?"Paused":"Active"});});l->addWidget(t,1);auto*r=new QHBoxLayout;l->addLayout(r);r->addWidget(button("Enable daily",[this]{int id=pickTask("Choose recurring task");if(id)change("Daily schedule enabled",[&]{return state.recurring.enable(id,state.tasks,currentLocalDate());},"Schedule already exists or task missing.");},true));r->addWidget(button("Pause",[this,t]{int id=selectedId(t);change("Schedule paused",[&]{return state.recurring.setPaused(id,true);});}));r->addWidget(button("Resume",[this,t]{int id=selectedId(t);change("Schedule resumed",[&]{return state.recurring.setPaused(id,false);});}));r->addWidget(button("Disable",[this,t]{int id=selectedId(t);change("Schedule removed",[&]{return state.recurring.remove(id);});}));r->addStretch();l->addWidget(label("Daily occurrences start on the next eligible date. Missed days are not backfilled.","muted"));}
    void remindersPage(QVBoxLayout*l){auto*t=table({"ID","Task","Next reminder","Repeat"});state.reminders.entries().forEach([&](const Reminder&r){row(t,{QString::number(r.taskId),titleFor(r.taskId),qs(formatReminderTime(r.dueAt)),r.repeatMinutes?QString("Every %1 min").arg(r.repeatMinutes):"Once"});});l->addWidget(t,1);auto*r=new QHBoxLayout;l->addLayout(r);r->addWidget(button("Add reminder",[this]{int id=pickTask("Choose unfinished task",true);if(!id)return;bool ok=false;int delay=QInputDialog::getInt(this,"Reminder","Delay in minutes (0 = now)",0,0,525600,1,&ok);if(!ok)return;int repeat=QInputDialog::getInt(this,"Reminder","Repeat interval (0 = once)",0,0,525600,1,&ok);if(ok)change("Reminder added",[&]{return state.reminders.add(id,delay,repeat,currentEpochSeconds(),state.tasks);},"Missing/completed task, duplicate reminder or queue full.");},true));r->addWidget(button("Remove",[this,t]{int id=selectedId(t);change("Reminder removed",[&]{return state.reminders.remove(id);});}));r->addWidget(button("Check now",[this]{tick();}));r->addStretch();l->addWidget(label("Delivered notifications (this session)","section"));auto*log=new QTextEdit;log->setPlainText(notifications.join("\n"));log->setReadOnly(true);log->setMaximumHeight(120);l->addWidget(log);}
    void categoriesPage(QVBoxLayout*l){auto*t=table({"Index","Category","Tasks"});for(int i=0;i<state.categories.size();++i){auto c=state.categories.getCategory(i);int n=0;state.tasks.forEach([&](const Task&t){if(t.getCategory()==c)++n;});row(t,{QString::number(i),qs(c),QString::number(n)});}l->addWidget(t,1);auto*r=new QHBoxLayout;l->addLayout(r);r->addWidget(button("Add category",[this]{bool ok=false;auto n=QInputDialog::getText(this,"Category","Name",QLineEdit::Normal,{},&ok).trimmed();if(ok)change("Category added",[&]{return !n.isEmpty()&&n.size()<=80&&state.categories.addCategory(ss(n));},"Empty/duplicate category or 20-category limit reached.");},true));r->addWidget(button("Remove category",[this,t]{auto*item=t->item(t->currentRow(),1);if(!item){warning("Select a category.");return;}auto name=ss(item->text());change("Category removed",[&]{return !state.tasks.usesCategory(name)&&state.categories.removeCategory(state.categories.findCategory(name));},"General or a category in use cannot be removed.");}));r->addStretch();}
    void dependenciesPage(QVBoxLayout*l){auto*t=table({"Prerequisite ID","Prerequisite","Dependent ID","Dependent","Ready"});state.dependencies.forEachEdge([&](int p,int d){row(t,{QString::number(p),titleFor(p),QString::number(d),titleFor(d),state.canComplete(d)?"Yes":"Blocked"});});l->addWidget(t,1);auto*r=new QHBoxLayout;l->addLayout(r);r->addWidget(button("Add dependency",[this]{int d=pickTask("Select dependent task");if(!d)return;int p=pickTask("Select prerequisite task");if(!p)return;change("Dependency added",[&]{return state.addDependency(d,p)==Graph::Result::Added;},"Invalid, duplicate, cyclic dependency or completed-task conflict.");},true));r->addWidget(button("Remove dependency",[this,t]{int p=selectedId(t);auto*item=t->item(t->currentRow(),2);if(!p||!item){warning("Select a dependency.");return;}int d=item->text().toInt();change("Dependency removed",[&]{return state.dependencies.removeDependency(d,p);});}));r->addStretch();l->addWidget(label("A prerequisite must be completed before its dependent task can be completed.","muted"));}
    void loadFrom(const QString& file){if(file.isEmpty())return;if(QMessageBox::question(this,"Replace current tasks","Load this file and replace the current workspace? Back up your data first.")!=QMessageBox::Yes)return;AppState candidate;std::string e;if(FileManager::load(pathOf(file),candidate,e)!=FileManager::LoadResult::Loaded){warning("Cannot load file: "+qs(e));return;}if(!FileManager::save(pathOf(dataFile),candidate,e)){warning("Could not save imported workspace: "+qs(e));return;}state.swap(candidate);history.clear();dirty=false;refresh();message("Workspace imported and saved.");}
    void settingsPage(QVBoxLayout*l){QVBoxLayout*v;auto*f=card(v);v->addWidget(label("Appearance & preferences","section"));auto*form=new QFormLayout;v->addLayout(form);auto* color=new QComboBox;color->addItems({"Amethyst","Blue","Teal","Green","Rose"});QStringList hex={"#b79bff","#80b6ff","#70d5d3","#83dfb0","#f69db9"};color->setCurrentIndex(qMax(0,int(hex.indexOf(accent))));auto* pr=new QComboBox;pr->addItems(priorities());pr->setCurrentIndex(qBound(0,prefs.value("priority",2).toInt(),3));auto* time=new QTimeEdit(QTime::fromString(prefs.value("time","23:59").toString(),"HH:mm"));time->setDisplayFormat("HH:mm");auto* sound=new QCheckBox("Play reminder sound");sound->setChecked(prefs.value("sound",true).toBool());form->addRow("Accent",color);form->addRow("Default priority",pr);form->addRow("Default due time",time);form->addRow("Notifications",sound);v->addWidget(button("Save preferences",[=]{accent=hex[color->currentIndex()];prefs.setValue("accent",accent);prefs.setValue("priority",pr->currentIndex());prefs.setValue("time",time->time().toString("HH:mm"));prefs.setValue("sound",sound->isChecked());prefs.sync();qApp->setStyleSheet(plannerStyleSheet(accent));message(prefs.status()==QSettings::NoError?"Preferences saved.":"Preferences could not be saved.");},true));l->addWidget(f);QVBoxLayout*w;auto*g=card(w);w->addWidget(label("Storage & backup","section"));w->addWidget(label(dataFile,"muted"));auto*r=new QHBoxLayout;w->addLayout(r);r->addWidget(button("Save now",[this]{if(save())message("Workspace saved.");else warning(status->text());}));r->addWidget(button("Create backup",[this]{std::string e;if(FileManager::save(pathOf(backupFile),state,e))message("Backup saved: "+backupFile);else warning(qs(e));}));r->addWidget(button("Restore backup",[this]{loadFrom(backupFile);}));r->addWidget(button("Import JSON",[this]{loadFrom(QFileDialog::getOpenFileName(this,"Import existing workspace",{},"JSON (*.json)"));}));r->addWidget(button("Export JSON",[this]{auto f=QFileDialog::getSaveFileName(this,"Export workspace","smarttask_export.json","JSON (*.json)");if(f.isEmpty())return;std::string e;if(FileManager::save(pathOf(f),state,e))message("Export saved.");else warning(qs(e));}));l->addWidget(g);l->addStretch();}
    void aboutPage(QVBoxLayout*l){QVBoxLayout*v;auto*f=card(v);v->addWidget(label("SmartTask Planner","heading"));v->addWidget(label("Qt Edition 2.0 · Plan. Focus. Achieve.","muted"));v->addWidget(label("A local task planner built with C++17 and Qt Widgets. Organize deadlines, categories, reminders and daily routines in a single workspace."));l->addWidget(f);l->addStretch();}
    void refresh(){// Rebuild a page only after a mutation; no animation or repeated mouse repaint.
        if(QApplication::activeModalWidget())return;
        if(page==Calendar&&calendar){fillCalendar();return;}
        if(page==All||page==Today||page==Upcoming||page==PriorityView||page==Pending||page==Completed){fillTasks();return;}
        if(page!=Settings&&page!=About)showPage(page);
    }
    void tick(){if(QApplication::activeModalWidget())return;try{auto today=currentLocalDate();auto now=currentEpochSeconds();bool due=false;state.recurring.forEach([&](const CircularLinkedList::Schedule&s){if(!s.paused&&today>s.lastGeneratedDate&&state.tasks.find(s.taskId))due=true;});state.reminders.entries().forEach([&](const Reminder&r){auto*t=state.tasks.find(r.taskId);if(r.dueAt<=now||!t||t->getStatus()==TaskStatus::Completed)due=true;});if(due){AppState candidate(state);int generated=candidate.generateRecurring(today);QStringList delivered;int n=candidate.reminders.check(now,candidate.tasks,[&](int id){auto*t=candidate.tasks.find(id);if(t)delivered<<qs(t->getTitle());});if(generated||n){state.swap(candidate);history.clear();dirty=true;bool ok=save();for(const auto& t:delivered){notifications.prepend(QDateTime::currentDateTime().toString("HH:mm")+" · "+t);if(notifications.size()>50)notifications.removeLast();}refresh();if(!delivered.isEmpty()&&prefs.value("sound",true).toBool())QApplication::beep();message(QString("Scheduler: %1 generated, %2 reminder(s). %3 %4").arg(generated).arg(delivered.size()).arg(ok?"Saved.":"Save failed.").arg(delivered.join(", ")));}}auto minute=qs(nowMinute());if(minute!=lastMinute){lastMinute=minute;if(!due&&(page==Dashboard||page<=Completed||page==Calendar))refresh();}}catch(const std::exception&e){message("Scheduler error: "+qs(e.what()));}}
public:
    explicit PlannerWindow(const QString& dir):dataDir(dir),dataFile(dir+"/smarttask_gui_data.json"),backupFile(dir+"/smarttask_gui_backup.json"),prefs(dir+"/settings.ini",QSettings::IniFormat){
        lock=std::make_unique<QLockFile>(dir+"/workspace.lock");if(!lock->tryLock(0))throw std::runtime_error("Workspace already open or cannot be locked.");std::string e;if(FileManager::load(pathOf(dataFile),state,e)==FileManager::LoadResult::Failed)throw std::runtime_error("Saved data could not be read (original preserved): "+e);
        accent=prefs.value("accent","#b79bff").toString();if(!QStringList{"#b79bff","#80b6ff","#70d5d3","#83dfb0","#f69db9"}.contains(accent))accent="#b79bff";qApp->setStyleSheet(plannerStyleSheet(accent));setWindowTitle("SmartTask Planner ");resize(1320,850);setMinimumSize(820,580);auto* root=new QWidget;root->setObjectName("canvas");setCentralWidget(root);auto* main=new QHBoxLayout(root);main->setContentsMargins(12,12,12,12);main->setSpacing(14);
        auto* sidebar=new QFrame;sidebar->setObjectName("sidebar");sidebar->setFixedWidth(218);auto* side=new QVBoxLayout(sidebar);side->setContentsMargins(12,14,12,14);side->addWidget(label("SmartTask","brand"));side->addWidget(label("Plan. Focus. Achieve.","muted"));auto* scroll=new QScrollArea;scroll->setWidgetResizable(true);scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);auto* list=new QWidget;auto* sl=new QVBoxLayout(list);sl->setContentsMargins(0,6,0,0);sl->setSpacing(3);nav=new QButtonGroup(this);nav->setExclusive(true);for(int i=0;i<pages.size();++i){auto*b=button(pages[i],[this,i]{if(i==All)searchValue.clear();showPage(i);});b->setObjectName("nav");b->setCheckable(true);nav->addButton(b,i);sl->addWidget(b);}sl->addStretch();scroll->setWidget(list);side->addWidget(scroll,1);side->addWidget(label("Your personal workspace","muted"));main->addWidget(sidebar);
        auto* right=new QVBoxLayout;main->addLayout(right,1);auto* top=new QHBoxLayout;right->addLayout(top);top->addStretch();globalSearch=new QLineEdit;globalSearch->setPlaceholderText("Search by task ID or title...");globalSearch->setMaximumWidth(420);top->addWidget(globalSearch,1);auto find=[this]{searchValue=globalSearch->text();showPage(All);};top->addWidget(button("Search",find));connect(globalSearch,&QLineEdit::returnPressed,this,find);top->addWidget(button("+ New task",[this]{editTask();},true));
        auto* sc=new QScrollArea;sc->setWidgetResizable(true);pageHost=new QWidget;content=new QVBoxLayout(pageHost);content->setContentsMargins(3,3,3,3);sc->setWidget(pageHost);right->addWidget(sc,1);status=label("Ready.","muted");right->addWidget(status);showPage(Dashboard);lastMinute=qs(nowMinute());auto* timer=new QTimer(this);connect(timer,&QTimer::timeout,this,[this]{tick();});timer->start(1000);}
    void showPage(int p){page=p;nav->button(p)->setChecked(true);if(currentPage){content->removeWidget(currentPage);currentPage->hide();currentPage->deleteLater();}taskTable=nullptr;calendar=nullptr;dayTable=nullptr;matchLabel=nullptr;search=nullptr;statusFilter=catFilter=priorityFilter=sortFilter=direction=nullptr;currentPage=new QWidget;auto*l=new QVBoxLayout(currentPage);l->setContentsMargins(4,4,4,4);l->setSpacing(12);l->addWidget(label(pages[p],"heading"));l->addWidget(label(subtitles[p],"muted"));switch(p){case Dashboard:dashboard(l);break;case All:case Today:case Upcoming:case PriorityView:case Pending:case Completed:tasksPage(l);break;case Calendar:calendarPage(l);break;case Recurring:recurringPage(l);break;case Reminders:remindersPage(l);break;case Categories:categoriesPage(l);break;case Dependencies:dependenciesPage(l);break;case Settings:settingsPage(l);break;case About:aboutPage(l);break;}content->addWidget(currentPage,1);}
protected:
    void closeEvent(QCloseEvent*e)override{if(dirty&&!save()&&QMessageBox::question(this,"Unsaved changes","Save failed. Close and lose unsaved changes?")!=QMessageBox::Yes){e->ignore();return;}e->accept();}
};
}
int main(int argc,char**argv){QApplication app(argc,argv);
    app.setStyle("Fusion");
    QPixmap logo(":/app_icon.png");
    if (logo.isNull()) {
        logo.load(":/app_icon.ico");
    }
    const QIcon plannerIcon(logo);
    if (logo.isNull()) {
        qWarning() << "SmartTask: icon resource missing or unreadable. Check resources.qrc and AUTORCC.";
    } else {
        app.setWindowIcon(plannerIcon);
        qInfo() << "SmartTask: logo loaded successfully" << logo.size();
    }
    QPalette palette;palette.setColor(QPalette::Window,QColor("#151419"));palette.setColor(QPalette::WindowText,QColor("#f1eef8"));palette.setColor(QPalette::Base,QColor("#211f28"));palette.setColor(QPalette::AlternateBase,QColor("#25222d"));palette.setColor(QPalette::Text,QColor("#f1eef8"));palette.setColor(QPalette::Button,QColor("#302c3b"));palette.setColor(QPalette::ButtonText,QColor("#f1eef8"));palette.setColor(QPalette::Highlight,QColor("#66518a"));palette.setColor(QPalette::HighlightedText,Qt::white);app.setPalette(palette);app.setOrganizationName("SmartTask");app.setApplicationName("SmartTaskQt");QString dir=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);if(dir.isEmpty()||!QDir().mkpath(dir)){QMessageBox::critical(nullptr,"SmartTask","Cannot create local workspace folder.");return 1;}try{PlannerWindow w(dir);if(!logo.isNull())w.setWindowIcon(plannerIcon);w.showMaximized();return app.exec();}catch(const std::exception&e){QMessageBox::critical(nullptr,"SmartTask",qs(e.what()));return 1;}}
