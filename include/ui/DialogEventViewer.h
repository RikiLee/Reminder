#pragma once
#include <QDialog>
#include <QEvent>
#include "ui_eventList.h"
#include "Ticker.h"

class QStandardItemModel;
namespace reminder
{
	class DialogEventViewer : public QDialog
	{
		Q_OBJECT
	public:
		explicit DialogEventViewer(QWidget* parent = nullptr);
		~DialogEventViewer();

		void setCurrentListIndex(int id) { ui.stackedWidget->setCurrentIndex(id); }

	private:
		Ui::DialogEventList ui;
		QStandardItemModel* m_historyListModel;
		QStandardItemModel* m_commonTreeViewModel;
		std::vector<std::pair<Schedule, size_t>> m_historyQueue;
		std::vector<std::pair<Schedule, size_t>> m_checkQueue;

		QString getShowInfo(const Schedule& sch) const;
		QString convertToString(Weekdays weekday) const;
		QString displayEffectText(DisplayEffect effect) const;


	public slots:
		void onHistoryQueueUpdate(const std::vector<std::pair<Schedule, size_t>> &hqs);
		void onCheckQueueUpdate(const std::vector<std::pair<Schedule, size_t>>& cqs);

	protected:
		void changeEvent(QEvent* event) override;
	};
}
