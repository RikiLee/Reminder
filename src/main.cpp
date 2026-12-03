#include <QApplication>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QActionGroup>
#include <QMessageBox>
#include <QStyleFactory>
#include <QLocalServer>
#include <QLocalSocket>
#include "ui/MainWindow.h"
#include "Ticker.h"
#include "LanguageManager.h"
#include "ui/NotifyWidget.h"
#ifdef _WIN32
	#define _CRTDBG_MAP_ALLOC
	#include <stdlib.h>
	#include <crtdbg.h>
#endif

int main(int argc, char *argv[]) 
{
#ifdef _WIN32
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF); // Enable memory leak detection
#endif

    QApplication app(argc, argv);

	QCoreApplication::setOrganizationName(QStringLiteral("RikiLee"));
	QCoreApplication::setApplicationName(QStringLiteral("Reminder"));

	auto& languageManager = reminder::LanguageManager::instance();
	languageManager.initialize();

	static const char* const uniqueAppName = "Reminder_UniqueAppServer";

	QLocalSocket socket;
	socket.connectToServer(uniqueAppName);
	if (socket.waitForConnected(500)) 
	{
#ifdef _WIN32
		_CrtDumpMemoryLeaks(); // Dump memory leaks
#endif
		return 1;
	}

	// 创建本地服务器
	QLocalServer server;
	if (!server.listen(uniqueAppName))
	{
#ifdef _WIN32
		_CrtDumpMemoryLeaks(); // Dump memory leaks
#endif
		return 1;
	}


	app.setStyle(QStyleFactory::create("Fusion"));

    reminder::MainWindow window;
	reminder::DialogMediaPlayer notifyDialog;

    QSystemTrayIcon trayIcon;

	QIcon icon;
	icon.addFile(QString::fromUtf8(":/images/Icon_min.png"), QSize(), QIcon::Mode::Normal, QIcon::State::Off);
	trayIcon.setIcon(icon);
	trayIcon.setToolTip(QCoreApplication::translate("Tray", "提醒"));

	QScopedPointer<QMenu> trayIconMenu(new QMenu());
	QAction* helpAction = trayIconMenu->addAction(QCoreApplication::translate("Tray", "帮助"));
	QAction* showAction = trayIconMenu->addAction(QCoreApplication::translate("Tray", "显示主界面"));

	QMenu* languageMenu = trayIconMenu->addMenu(QCoreApplication::translate("Tray", "语言"));
	QAction* chineseAction = languageMenu->addAction(QStringLiteral("中文"));
	QAction* englishAction = languageMenu->addAction(QStringLiteral("English"));
	chineseAction->setCheckable(true);
	englishAction->setCheckable(true);
	chineseAction->setChecked(languageManager.language() == reminder::LanguageManager::Language::Chinese);
	englishAction->setChecked(languageManager.language() == reminder::LanguageManager::Language::English);

	QActionGroup* languageGroup = new QActionGroup(trayIconMenu.get());
	languageGroup->setExclusive(true);
	languageGroup->addAction(chineseAction);
	languageGroup->addAction(englishAction);

	trayIconMenu->addSeparator();
	QAction* exitAction = trayIconMenu->addAction(QCoreApplication::translate("Tray", "退出"));
	trayIcon.setContextMenu(trayIconMenu.get());

	QObject::connect(chineseAction, &QAction::triggered,
		[&languageManager]() { languageManager.setLanguage(reminder::LanguageManager::Language::Chinese); });
	QObject::connect(englishAction, &QAction::triggered,
		[&languageManager]() { languageManager.setLanguage(reminder::LanguageManager::Language::English); });
	QObject::connect(&languageManager, &reminder::LanguageManager::languageChanged,
		[&](reminder::LanguageManager::Language)
		{
			trayIcon.setToolTip(QCoreApplication::translate("Tray", "提醒"));
			helpAction->setText(QCoreApplication::translate("Tray", "帮助"));
			showAction->setText(QCoreApplication::translate("Tray", "显示主界面"));
			exitAction->setText(QCoreApplication::translate("Tray", "退出"));
			languageMenu->setTitle(QCoreApplication::translate("Tray", "语言"));
			chineseAction->setChecked(languageManager.language() == reminder::LanguageManager::Language::Chinese);
			englishAction->setChecked(languageManager.language() == reminder::LanguageManager::Language::English);
		});

	QObject::connect(helpAction, &QAction::triggered, [&window]() {
		QMessageBox::information(&window,
			QCoreApplication::translate("Tray", "帮助"),
			QCoreApplication::translate("Tray", "编辑文件用以更改设置"));
	});
	QObject::connect(showAction, &QAction::triggered, &window, &QMainWindow::show);
	QObject::connect(exitAction, &QAction::triggered, 
		[&app]() 
		{ 
			app.quit();  
#ifdef _WIN32
	        _CrtDumpMemoryLeaks(); // Dump memory leaks
#endif
		}
	);

	QObject::connect(&trayIcon, &QSystemTrayIcon::activated, 
		[&window](QSystemTrayIcon::ActivationReason reason) 
		{ 
			if (reason == QSystemTrayIcon::DoubleClick) { window.show(); }
		}
	);

	trayIcon.show();

    window.show();

    return app.exec();
}