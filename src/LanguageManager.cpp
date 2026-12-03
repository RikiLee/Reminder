#include "LanguageManager.h"
#include <QCoreApplication>
#include <QDebug>
#include <QLibraryInfo>
#include <QSettings>
#include <QStringList>

namespace reminder
{
	namespace
	{
		constexpr auto kLanguageKey = "ui/language";
		constexpr auto kEnglishCatalog = ":/i18n/reminder_en.qm";
		constexpr auto kChineseQtCatalog = "qtbase_zh_CN";
	}

	LanguageManager& LanguageManager::instance()
	{
		static LanguageManager* manager = nullptr;
		if (manager == nullptr)
		{
			Q_ASSERT(QCoreApplication::instance() != nullptr);
			manager = new LanguageManager(QCoreApplication::instance());
		}
		return *manager;
	}

	LanguageManager::LanguageManager(QObject* parent)
		: QObject(parent)
	{
		QLocale::setDefault(locale(Language::Chinese));
	}

	void LanguageManager::initialize()
	{
		if (m_initialized)
		{
			return;
		}

		QSettings settings;
		const QString saved = settings.value(QString::fromLatin1(kLanguageKey)).toString();
		Language language = systemLanguage();
		if (saved == code(Language::English))
		{
			language = Language::English;
		}
		else if (saved == code(Language::Chinese))
		{
			language = Language::Chinese;
		}

		applyLanguage(language);
	}

	void LanguageManager::setLanguage(Language language)
	{
		if (m_initialized && language == m_language)
		{
			return;
		}

		applyLanguage(language);

		QSettings settings;
		settings.setValue(QString::fromLatin1(kLanguageKey), code(language));
	}

	void LanguageManager::applyLanguage(Language language)
	{
		m_language = language;
		QLocale::setDefault(locale(language));

		QCoreApplication::removeTranslator(&m_appTranslator);
		QCoreApplication::removeTranslator(&m_qtTranslator);

		if (language == Language::English)
		{
			if (m_appTranslator.load(QString::fromLatin1(kEnglishCatalog)))
			{
				QCoreApplication::installTranslator(&m_appTranslator);
			}
			else
			{
				// 翻译文件缺失时回退到中文，避免界面语言与勾选状态不一致
				qWarning() << "LanguageManager: failed to load" << kEnglishCatalog;
				m_language = Language::Chinese;
				QLocale::setDefault(locale(Language::Chinese));
			}
		}
		else
		{
			// 中文是源语言，只需要给 Qt 自带的对话框/控件加载中文翻译。
			// 部署后的 Qt 翻译位于 exe 目录的 translations 下，优先从那里加载。
			const QStringList translationDirs = {
				QCoreApplication::applicationDirPath() + QStringLiteral("/translations"),
				QLibraryInfo::path(QLibraryInfo::TranslationsPath)
			};
			for (const QString& dir : translationDirs)
			{
				if (m_qtTranslator.load(QString::fromLatin1(kChineseQtCatalog), dir))
				{
					QCoreApplication::installTranslator(&m_qtTranslator);
					break;
				}
			}
		}

		m_initialized = true;
		emit languageChanged(m_language);
	}

	QLocale LanguageManager::locale(Language language)
	{
		return language == Language::English
			? QLocale(QLocale::English, QLocale::UnitedStates)
			: QLocale(QLocale::Chinese, QLocale::China);
	}

	QString LanguageManager::code(Language language)
	{
		return language == Language::English ? QStringLiteral("en") : QStringLiteral("zh_CN");
	}

	LanguageManager::Language LanguageManager::systemLanguage()
	{
		return QLocale::system().language() == QLocale::Chinese
			? Language::Chinese
			: Language::English;
	}
}
