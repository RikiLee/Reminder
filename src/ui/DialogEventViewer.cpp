#include "ui/DialogEventViewer.h"
#include "ui/TaskItemDelegate.h"
#include "ui/MainWindow.h"
#include <QStandardItemModel>

namespace reminder
{
	namespace
	{
		QString twoDigits(unsigned int value)
		{
			return QString::number(value).rightJustified(2, QLatin1Char('0'));
		}
	}

	DialogEventViewer::DialogEventViewer(QWidget* parent)
		: QDialog(parent)
	{
		ui.setupUi(this);

		ListViewTaskItemDelegate* listViewDelegate = new ListViewTaskItemDelegate(this);
		m_historyListModel = new QStandardItemModel(this);
		ui.listView_history->setItemDelegate(listViewDelegate);
		ui.listView_history->setModel(m_historyListModel);
		ui.listView_history->setSelectionMode(QAbstractItemView::SingleSelection);
		ui.listView_history->setEditTriggers(QAbstractItemView::NoEditTriggers);

		assert(dynamic_cast<MainWindow*>(parent) != nullptr);
		TreeViewTaskItemDelegate* treeViewDelegate = new TreeViewTaskItemDelegate(static_cast<MainWindow*>(parent), this);
		m_commonTreeViewModel = new QStandardItemModel(this);
		ui.treeView->setItemDelegate(treeViewDelegate);
		ui.treeView->setModel(m_commonTreeViewModel);
		ui.treeView->setSelectionMode(QAbstractItemView::SingleSelection);
		ui.treeView->setEditTriggers(QAbstractItemView::NoEditTriggers);
		ui.treeView->setHeaderHidden(true);
		ui.treeView->expandAll();

		QStandardItem* onceEventRoot = new QStandardItem();
		onceEventRoot->setData(tr("一次性事件"), Qt::DisplayRole);
		m_commonTreeViewModel->appendRow(onceEventRoot);
		QStandardItem* loopEventRoot = new QStandardItem();
		loopEventRoot->setData(tr("循环事件"), Qt::DisplayRole);
		m_commonTreeViewModel->appendRow(loopEventRoot);


		auto& ticker = Ticker::instance();
		connect(&ticker, &Ticker::updateHistoryQueues, this, &DialogEventViewer::onHistoryQueueUpdate);
		connect(&ticker, &Ticker::updateCheckQueues, this, &DialogEventViewer::onCheckQueueUpdate);
		ticker.emitUpdateQueuesOnce();
	}

	DialogEventViewer::~DialogEventViewer()
	{
	}

	QString DialogEventViewer::getShowInfo(const Schedule& sch) const
	{
		const auto& tp = sch.m_timePoint;
		const bool hasTime = (tp.hour != ScheduleTime::DoNotCheckHour);
		const QString month = twoDigits(tp.month);
		const QString day = twoDigits(tp.day);
		const QString hour = twoDigits(tp.hour);
		const QString minute = twoDigits(tp.minute);

		QString info = QString::fromStdString(sch.m_event) + "  ";
		if (sch.m_scheduleType == ScheduleType::Once)
		{
			if (hasTime)
			{
				info += tr("%1年%2月%3日 %4时%5分")
					.arg(static_cast<uint>(tp.year)).arg(month).arg(day).arg(hour).arg(minute);
			}
			else
			{
				info += tr("%1年%2月%3日").arg(static_cast<uint>(tp.year)).arg(month).arg(day);
			}
		}
		else
		{
			switch (sch.m_loopType)
			{
			case LoopType::EveryYear:
				info += hasTime
					? tr("每年 %1月%2日 %3时%4分").arg(month, day, hour, minute)
					: tr("每年 %1月%2日").arg(month, day);
				break;
			case LoopType::EveryMonth:
				info += hasTime
					? tr("每月 %1日 %2时%3分").arg(day, hour, minute)
					: tr("每月 %1日").arg(day);
				break;
			case LoopType::EveryWeek:
				info += hasTime
					? tr("每周 %1 %2时%3分").arg(convertToString(tp.weekday), hour, minute)
					: tr("每周 %1").arg(convertToString(tp.weekday));
				break;
			case LoopType::EveryDay:
				info += hasTime
					? tr("每天 %1时%2分").arg(hour, minute)
					: tr("每天");
				break;
			case LoopType::EveryHour:
				info += tr("每小时 %1分").arg(minute);
				break;
			default:
				break;
			}
		}
		info += "  " + displayEffectText(sch.m_displayEffect);
		return info;
	}

	QString DialogEventViewer::convertToString(Weekdays weekday) const
	{
		switch (weekday)
		{
		case Weekdays::Sunday:
			return tr("星期日");
		case Weekdays::Monday:
			return tr("星期一");
		case Weekdays::Tuesday:
			return tr("星期二");
		case Weekdays::Wednesday:
			return tr("星期三");
		case Weekdays::Thursday:
			return tr("星期四");
		case Weekdays::Friday:
			return tr("星期五");
		case Weekdays::Saturday:
			return tr("星期六");
		case Weekdays::None:
		default:
			return QString();
		}
	}

	QString DialogEventViewer::displayEffectText(DisplayEffect effect) const
	{
		switch (effect)
		{
		case DisplayEffect::Text:
			return tr("文本");
		case DisplayEffect::Image:
			return tr("图片");
		case DisplayEffect::Audio:
			return tr("音频");
		case DisplayEffect::Video:
			return tr("视频");
		case DisplayEffect::WebSite:
			return tr("网站");
		case DisplayEffect::Application:
			return tr("应用");
		default:
			return QString();
		}
	}

	void DialogEventViewer::onHistoryQueueUpdate(const std::vector<std::pair<Schedule, size_t>>& hqs)
	{
		m_historyQueue = hqs;
		m_historyListModel->clear();
		for (const auto& [sch, id] : hqs)
		{
			QStandardItem* item = new QStandardItem();
			item->setData(getShowInfo(sch), Qt::DisplayRole);
			item->setData(id, Qt::UserRole);
			m_historyListModel->appendRow(item);
		}
	}

	void DialogEventViewer::onCheckQueueUpdate(const std::vector<std::pair<Schedule, size_t>>& cqs)
	{
		m_checkQueue = cqs;
		m_commonTreeViewModel->clear();
		QStandardItem* onceEventRoot = new QStandardItem();
		onceEventRoot->setData(tr("一次性事件"), Qt::DisplayRole);
		m_commonTreeViewModel->appendRow(onceEventRoot);
		QStandardItem* loopEventRoot = new QStandardItem();
		loopEventRoot->setData(tr("循环事件"), Qt::DisplayRole);
		m_commonTreeViewModel->appendRow(loopEventRoot);
		for (const auto& [sch, id] : cqs)
		{
			const QString str = getShowInfo(sch);
			if (sch.m_scheduleType == ScheduleType::Once)
			{
				QStandardItem* item = new QStandardItem();
				item->setData(str, Qt::DisplayRole);
				item->setData(id, Qt::UserRole);
				onceEventRoot->appendRow(item);
			}
			else
			{
				QStandardItem* item = new QStandardItem();
				item->setData(str, Qt::DisplayRole);
				item->setData(id, Qt::UserRole);
				loopEventRoot->appendRow(item);
			}
		}
		ui.treeView->expandAll();
	}

	void DialogEventViewer::changeEvent(QEvent* event)
	{
		if (event->type() == QEvent::LanguageChange)
		{
			ui.retranslateUi(this);
			onHistoryQueueUpdate(m_historyQueue);
			onCheckQueueUpdate(m_checkQueue);
		}
		QDialog::changeEvent(event);
	}

}
