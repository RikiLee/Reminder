#pragma once
#include <QObject>
#include <QLocale>
#include <QTranslator>

namespace reminder
{
	// 负责加载/卸载翻译文件、切换界面语言并持久化用户选择。
	class LanguageManager final : public QObject
	{
		Q_OBJECT
	public:
		enum class Language
		{
			Chinese,
			English
		};
		Q_ENUM(Language)

		static LanguageManager& instance();

		// 读取上次选择（没有记录时跟随系统语言）并应用
		void initialize();

		Language language() const noexcept { return m_language; }
		void setLanguage(Language language);

		// 语言对应的区域设置，用于日期/星期/日历等本地化显示
		static QLocale locale(Language language);
		static QString code(Language language);

	signals:
		void languageChanged(reminder::LanguageManager::Language language);

	private:
		explicit LanguageManager(QObject* parent = nullptr);
		~LanguageManager() override = default;

		static Language systemLanguage();
		void applyLanguage(Language language);

		QTranslator m_appTranslator;
		QTranslator m_qtTranslator;
		Language m_language = Language::Chinese;
		bool m_initialized = false;
	};
}
