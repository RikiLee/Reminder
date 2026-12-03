#include "ui/NotifyWidget.h"
#include <iomanip>
#include <sstream>
#include <QStyle>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QMediaDevices>
#include <QAudioDevice>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QProcess>
#include <QUrl>
#ifdef WIN32
#include <Windows.h>
#include <shellapi.h>
#endif

namespace reminder
{
	DialogMediaPlayer::DialogMediaPlayer(QWidget* parent)
		: QDialog(parent)
	{
		setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
		ui.setupUi(this);

		hide();

		m_mediaDevices = new QMediaDevices(this);
		m_mediaPlayer = new QMediaPlayer(this);
		m_audioOutput = new QAudioOutput(this);
		m_mediaPlayer->setAudioOutput(m_audioOutput);
		m_audioOutput->setVolume(1.f);

		connect(m_mediaDevices, &QMediaDevices::audioOutputsChanged,
			[this]() 
			{
				m_audioOutput->setDevice(QMediaDevices::defaultAudioOutput());
			}
		);

		/// audio player
		// play or pause
		connect(ui.pushButton_playAudio, &QPushButton::clicked,
			[this]()
			{
				if (m_mediaPlayer->isPlaying())
				{
					ui.pushButton_playAudio->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::MediaPlaybackStart));
					m_mediaPlayer->pause();
				}
				else
				{
					ui.pushButton_playAudio->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::MediaPlaybackPause));
					m_mediaPlayer->play();
				}
			}
		);
		// volume
		connect(ui.horizontalSlider_volumeAudio, &QSlider::sliderMoved, 
			[this](int value) 
			{ 
				float volume = static_cast<float>(value) / 100.f;
				m_audioOutput->setVolume(volume);
				if (volume > 0.66f)
				{
					ui.pushButton_mutexAudio->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeHigh));
				}
				else if (volume > 0.33f)
				{
					ui.pushButton_mutexAudio->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeMedium));
				}
				else
				{
					ui.pushButton_mutexAudio->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeLow));
				}
			}
		);
		connect(ui.pushButton_mutexAudio, &QPushButton::clicked,
			[this]()
			{
				float v = m_audioOutput->volume();
				if (v == 0.f)
				{
					ui.horizontalSlider_volumeAudio->setEnabled(true);
					float volume = static_cast<float>(ui.horizontalSlider_volumeAudio->value()) / 100.f;
					m_audioOutput->setVolume(volume);
					if (volume > 0.66f)
					{
						ui.pushButton_mutexAudio->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeHigh));
					}
					else if (volume > 0.33f)
					{
						ui.pushButton_mutexAudio->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeMedium));
					}
					else
					{
						ui.pushButton_mutexAudio->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeLow));
					}
				}
				else
				{
					ui.horizontalSlider_volumeAudio->setDisabled(true);
					m_audioOutput->setVolume(0.f);
					ui.pushButton_mutexAudio->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeMuted));
				}
			});
		// progress
		auto maxRangeValue = ui.horizontalSlider_progressAudio->maximum();
		connect(ui.horizontalSlider_progressAudio, &QSlider::sliderPressed,
			[this]()
			{
				m_progressPressed = true;
			}
		);
		connect(ui.horizontalSlider_progressAudio, &QSlider::sliderReleased,
			[this, maxRangeValue]()
			{
				qint64 pos = static_cast<qint64>(
					static_cast<double>(ui.horizontalSlider_progressAudio->value() * m_videoDuration) / static_cast<double>(maxRangeValue));
				m_mediaPlayer->setPosition(pos);

				auto timeStr = convertToTimeString(pos, m_audioDuration);
				ui.label_timeAudio->setText(QString::fromStdString(timeStr));
			}
		);
		connect(m_mediaPlayer, &QMediaPlayer::positionChanged,
			[this, maxRangeValue](qint64 pos)
			{
				if (!m_progressPressed)
				{
					// update progress
					int v = pos * maxRangeValue / m_audioDuration;
					ui.horizontalSlider_progressAudio->setValue(v);
				}
				// update play time
				auto timeStr = convertToTimeString(pos, m_audioDuration);
				ui.label_timeAudio->setText(QString::fromStdString(timeStr));
			}
		);
		connect(m_mediaPlayer, &QMediaPlayer::durationChanged, this, &DialogMediaPlayer::onAudioDurationChanged);

		/// video player
		m_mediaPlayer->setVideoOutput(ui.widget_Video);
		// play or pause
		connect(ui.pushButton_playVideo, &QPushButton::clicked, 
			[this]()
			{
				if (m_mediaPlayer->isPlaying())
				{
					ui.pushButton_playVideo->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::MediaPlaybackStart));
					m_mediaPlayer->pause();
				}
				else
				{
					ui.pushButton_playVideo->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::MediaPlaybackPause));
					m_mediaPlayer->play();
				}
			}
		);
		// volume
		connect(ui.horizontalSlider_volumeVideo, &QSlider::sliderMoved, 
			[this](int value) 
			{ 
				float volume = static_cast<float>(value) / 100.f;
				m_audioOutput->setVolume(volume);
				if (volume > 0.66f)
				{
					ui.pushButton_mutexVideo->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeHigh));
				}
				else if (volume > 0.33f)
				{
					ui.pushButton_mutexVideo->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeMedium));
				}
				else
				{
					ui.pushButton_mutexVideo->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeLow));
				}
			}
		);
		connect(ui.pushButton_mutexVideo, &QPushButton::clicked, 
			[this]() 
			{ 
				float v = m_audioOutput->volume();
				if (v == 0.f) 
				{
					ui.horizontalSlider_volumeVideo->setEnabled(true);
					float volume = static_cast<float>(ui.horizontalSlider_volumeVideo->value()) / 100.f;
					m_audioOutput->setVolume(volume);
					if (volume > 0.66f)
					{
						ui.pushButton_mutexVideo->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeHigh));
					}
					else if (volume > 0.33f)
					{
						ui.pushButton_mutexVideo->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeMedium));
					}
					else
					{
						ui.pushButton_mutexVideo->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeLow));
					}
				}
				else
				{
					ui.horizontalSlider_volumeVideo->setDisabled(true);
					m_audioOutput->setVolume(0.f);
					ui.pushButton_mutexVideo->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeMuted));
				}
			});
		// progress
		maxRangeValue = ui.horizontalSlider_progressVideo->maximum();
		connect(ui.horizontalSlider_progressVideo, &QSlider::sliderPressed,
			[this, maxRangeValue]()
			{
				m_progressPressed = true;
			}
		);
		connect(ui.horizontalSlider_progressVideo, &QSlider::sliderReleased, 
			[this, maxRangeValue]()
			{
				qint64 pos = static_cast<qint64>(
					static_cast<double>(ui.horizontalSlider_progressVideo->value() * m_videoDuration) / static_cast<double>(maxRangeValue));
				m_mediaPlayer->setPosition(pos);

				auto timeStr = convertToTimeString(pos, m_videoDuration);
				ui.label_timeVideo->setText(QString::fromStdString(timeStr));

				m_progressPressed = false;
			}
		);
		connect(m_mediaPlayer, &QMediaPlayer::positionChanged, 
			[this, maxRangeValue](qint64 pos)
			{
				if (!m_progressPressed)
				{
					// update progress
					int v = pos * maxRangeValue / m_videoDuration;
					ui.horizontalSlider_progressVideo->setValue(v);
				}
				// update play time
				auto timeStr = convertToTimeString(pos, m_videoDuration);
				ui.label_timeVideo->setText(QString::fromStdString(timeStr));
			}
		);
		connect(m_mediaPlayer, &QMediaPlayer::durationChanged, this, &DialogMediaPlayer::onVideoDurationChanged);

		auto& ticker = Ticker::instance();
		connect(&ticker, &Ticker::updateClock, this, &DialogMediaPlayer::updateDisplay);
		connect(&ticker, &Ticker::showNotification, this, &DialogMediaPlayer::showNotification);
		connect(&ticker, &Ticker::showOutOfDateNotification, this, &DialogMediaPlayer::showOutOfDateNotification);

		connect(ui.pushButton_close, &QPushButton::clicked, this, &DialogMediaPlayer::onOK);


	}

	DialogMediaPlayer::~DialogMediaPlayer()
	{
	}

	void DialogMediaPlayer::display()
	{
		const auto displayEffect = m_currentSch.m_displayEffect;

		// 网站和应用都由系统外部打开，没有对应的内容页，也不需要弹出提醒窗口
		if (displayEffect == DisplayEffect::WebSite || displayEffect == DisplayEffect::Application)
		{
			const bool isApplication = (displayEffect == DisplayEffect::Application);
			QString errorMessage;
			if (!openExternal(QString::fromStdString(m_currentSch.m_mediaURL), isApplication, &errorMessage))
			{
				QMessageBox::warning(this,
					isApplication ? tr("启动应用失败") : tr("打开网页失败"),
					errorMessage);
			}
			return;
		}

		m_progressPressed = false;
		ui.stackedWidget->setCurrentIndex(static_cast<int>(displayEffect));
		ui.label_event->setText(QString::fromStdString(m_currentSch.m_event));
		switch (displayEffect)
		{
		case DisplayEffect::Text:
			ui.label_description->setText(QString::fromStdString(m_currentSch.m_description));
			break;
		case DisplayEffect::Image:
			ui.page_Image->setImage(QString::fromStdString(m_currentSch.m_mediaURL));
			break;
		case DisplayEffect::Audio:
			m_mediaPlayer->setSource(QUrl(QString::fromStdString(m_currentSch.m_mediaURL)));
			ui.pushButton_playAudio->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::MediaPlaybackPause));
			m_mediaPlayer->play();
			break;
		case DisplayEffect::Video:
			m_mediaPlayer->setSource(QUrl(QString::fromStdString(m_currentSch.m_mediaURL)));
			ui.pushButton_playVideo->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::MediaPlaybackPause));
			m_mediaPlayer->play();
			break;
		default:
			break;
		}
		show();
		m_showStartTime = std::chrono::system_clock::now();
	}

	bool DialogMediaPlayer::openExternal(const QString& target, bool isApplication, QString* errorMessage)
	{
		const QString targetPath = target.trimmed();
		if (targetPath.isEmpty())
		{
			if (errorMessage)
			{
				*errorMessage = isApplication ? tr("未指定要启动的应用程序") : tr("未指定要打开的网址");
			}
			return false;
		}

		const QFileInfo info(targetPath);
		if (isApplication && !info.isFile())
		{
			if (errorMessage)
			{
				*errorMessage = tr("应用程序不存在：%1").arg(targetPath);
			}
			return false;
		}

#ifdef WIN32
		const std::wstring file = (isApplication ? QDir::toNativeSeparators(info.absoluteFilePath()) : targetPath).toStdWString();
		// 应用程序以自身所在目录作为工作目录启动，避免依赖相对路径的资源加载失败
		const std::wstring workingDirectory = isApplication
			? QDir::toNativeSeparators(info.absolutePath()).toStdWString()
			: std::wstring();

		SHELLEXECUTEINFOW execInfo{};
		execInfo.cbSize = sizeof(execInfo);
		execInfo.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOCLOSEPROCESS;
		execInfo.lpVerb = L"open";
		execInfo.lpFile = file.c_str();
		execInfo.lpDirectory = isApplication ? workingDirectory.c_str() : nullptr;
		execInfo.nShow = SW_SHOWNORMAL;

		if (!ShellExecuteExW(&execInfo))
		{
			const DWORD error = GetLastError();
			if (errorMessage)
			{
				*errorMessage = isApplication
					? tr("无法启动应用程序“%1”（系统错误码 %2）").arg(targetPath).arg(static_cast<qulonglong>(error))
					: tr("无法打开网址“%1”（系统错误码 %2）").arg(targetPath).arg(static_cast<qulonglong>(error));
			}
			return false;
		}
		// 只负责启动，不跟踪该进程的生命周期
		if (execInfo.hProcess != nullptr)
		{
			CloseHandle(execInfo.hProcess);
		}
		return true;
#else
		if (isApplication)
		{
			if (!QProcess::startDetached(QDir::toNativeSeparators(info.absoluteFilePath()), QStringList(), info.absolutePath()))
			{
				if (errorMessage)
				{
					*errorMessage = tr("无法启动应用程序：%1").arg(targetPath);
				}
				return false;
			}
			return true;
		}

		if (!QDesktopServices::openUrl(QUrl(targetPath)))
		{
			if (errorMessage)
			{
				*errorMessage = tr("无法打开网址：%1").arg(targetPath);
			}
			return false;
		}
		return true;
#endif
	}

	std::string DialogMediaPlayer::convertToTimeString(qint64 position, qint64 duration)
	{
		auto totalSeconds = position / 1000;
		auto hours = totalSeconds / 3600;
		auto remainingSeconds = totalSeconds % 3600;
		auto minutes = remainingSeconds / 60;
		auto seconds = remainingSeconds % 60;

		std::ostringstream oss;
		oss << std::setfill('0') << std::setw(2) << hours << ":"
			<< std::setfill('0') << std::setw(2) << minutes << ":"
			<< std::setfill('0') << std::setw(2) << seconds << '/';

		totalSeconds = duration / 1000;
		hours = totalSeconds / 3600;
		remainingSeconds = totalSeconds % 3600;
		minutes = remainingSeconds / 60;
		seconds = remainingSeconds % 60;

		oss << std::setfill('0') << std::setw(2) << hours << ":"
			<< std::setfill('0') << std::setw(2) << minutes << ":"
			<< std::setfill('0') << std::setw(2) << seconds;

		return oss.str();
	}

	void DialogMediaPlayer::updateDisplay()
	{
		if (isHidden())
		{
			if (!m_outOfDateQueue.empty())
			{
				m_currentSch = m_outOfDateQueue.front();
				m_outOfDateQueue.pop();
				display();
			}
			else if (!m_commonQueue.empty())
			{
				m_currentSch = m_commonQueue.front();
				m_commonQueue.pop();
				display();
			}
		}
		else
		{
			if (m_currentSch.m_displayEffect == DisplayEffect::Video) 
			{
				int v = ui.horizontalSlider_progressVideo->value();
				if (v >= ui.horizontalSlider_progressVideo->maximum())
				{
					m_mediaPlayer->stop();
					hide();
					ui.progressBar->setValue(0);
				}
				else
				{
					ui.progressBar->setValue(v / 10);
				}
			}
			else if (m_currentSch.m_displayEffect == DisplayEffect::Audio)
			{
				int v = ui.horizontalSlider_progressAudio->value();
				if (v >= ui.horizontalSlider_progressAudio->maximum())
				{
					m_mediaPlayer->stop();
					hide();
					ui.progressBar->setValue(0);
				}
				else
				{
					ui.progressBar->setValue(v / 10);
				}
			}
			else
			{
				const int maxRangeValue = ui.progressBar->maximum();
				auto currentTime = std::chrono::system_clock::now();
				auto milliSec = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - m_showStartTime).count();
				int v = static_cast<int>(0.002 * milliSec);
				if (v >= maxRangeValue)
				{
					hide();
					ui.progressBar->setValue(0);
				}
				else
				{
					ui.progressBar->setValue(v);
				}
			}
		}
	}

	void DialogMediaPlayer::onVideoDurationChanged(qint64 duration)
	{
		m_videoDuration = duration;
		auto str = convertToTimeString(m_mediaPlayer->position(), m_videoDuration);
		ui.label_timeVideo->setText(QString::fromStdString(str));
	}

	void DialogMediaPlayer::onAudioDurationChanged(qint64 duration)
	{
		m_audioDuration = duration;
		auto str = convertToTimeString(m_mediaPlayer->position(), m_audioDuration);
		ui.label_timeAudio->setText(QString::fromStdString(str));
	}

	void DialogMediaPlayer::onOK()
	{
		switch (m_currentSch.m_displayEffect)
		{
		case DisplayEffect::Text:
			break;
		case DisplayEffect::Image:
			break;
		case DisplayEffect::Audio:
			m_mediaPlayer->stop();
			break;
		case DisplayEffect::Video:
			m_mediaPlayer->stop();
			break;
		default:
			break;
		}
		hide();
	}

	void DialogMediaPlayer::changeEvent(QEvent* event)
	{
		if (event->type() == QEvent::LanguageChange)
		{
			ui.retranslateUi(this);
			// retranslateUi 会清空动态标签，恢复当前提醒的内容
			if (!isHidden() && !m_currentSch.m_event.empty())
			{
				ui.label_event->setText(QString::fromStdString(m_currentSch.m_event));
				if (m_currentSch.m_displayEffect == DisplayEffect::Text)
				{
					ui.label_description->setText(QString::fromStdString(m_currentSch.m_description));
				}
			}
		}
		QDialog::changeEvent(event);
	}

	void DialogMediaPlayer::showOutOfDateNotification(std::queue<Schedule>& schedules)
	{
		while (!schedules.empty())
		{
			Schedule sch = schedules.front();
			schedules.pop();
			m_outOfDateQueue.push(sch);
		}
	}

	void DialogMediaPlayer::showNotification(std::queue<Schedule>& schedules)
	{
		while (!schedules.empty())
		{
			Schedule sch = schedules.front();
			schedules.pop();
			m_commonQueue.push(sch);
		}
	}

}