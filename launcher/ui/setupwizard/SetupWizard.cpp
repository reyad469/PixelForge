#include "SetupWizard.h"

#include "JavaWizardPage.h"
#include "LanguageWizardPage.h"

#include <Application.h>
#include <FileSystem.h>
#include "translations/TranslationsModel.h"

#include <BuildConfig.h>
#include <QAbstractButton>
#include <QPainter>
#include <QPainterPath>

#include "ui/pixelforge/Tokens.h"

namespace {

// PixelForge setup rail: the launcher identity and the list of setup steps, with the current step highlighted.
class SetupStepRail : public QWidget {
   public:
    explicit SetupStepRail(QWizard* wizard) : QWidget(wizard), m_wizard(wizard)
    {
        setFixedWidth(220);
        setAttribute(Qt::WA_StyledBackground, false);
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        using namespace PixelForge::Tokens;
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        QLinearGradient bg(0, 0, 0, height());
        bg.setColorAt(0, color(Primary).darker(330));
        bg.setColorAt(1, color(SidebarBackground));
        p.fillRect(rect(), bg);
        p.setPen(color(Border));
        p.drawLine(width() - 1, 0, width() - 1, height());

        const int left = 24;
        int y = 32;
        const QPixmap logo = APPLICATION->logo().pixmap(48, 48);
        p.drawPixmap(left, y, logo);
        y += 48 + 14;

        QFont titleFont = font();
        titleFont.setPointSizeF(FontTitle + 2);
        titleFont.setWeight(QFont::Bold);
        p.setFont(titleFont);
        p.setPen(color(Text));
        p.drawText(QRect(left, y, width() - left * 2, 24), Qt::AlignLeft | Qt::AlignVCenter, BuildConfig.LAUNCHER_DISPLAYNAME);
        y += 24;

        QFont small = font();
        small.setPointSizeF(FontBody);
        p.setFont(small);
        p.setPen(color(TextMuted));
        p.drawText(QRect(left, y, width() - left * 2, 20), Qt::AlignLeft | Qt::AlignVCenter, SetupWizard::tr("Quick setup"));
        y += 44;

        const QList<int> ids = m_wizard->pageIds();
        const int current = m_wizard->currentId();
        const int currentIndex = static_cast<int>(ids.indexOf(current));
        QFont stepFont = font();
        stepFont.setPointSizeF(FontBody);
        for (int i = 0; i < ids.size(); ++i) {
            const QWizardPage* page = m_wizard->page(ids.at(i));
            QString title = page ? page->title() : QString();
            if (title.isEmpty()) {
                title = SetupWizard::tr("Step %1").arg(i + 1);
            }
            const bool done = i < currentIndex;
            const bool active = i == currentIndex;
            const QRectF dot(left, y, 24, 24);
            if (i + 1 < ids.size()) {
                p.setPen(QPen(done ? color(Primary) : color(Border), 2));
                p.drawLine(QPointF(dot.center().x(), dot.bottom() + 4), QPointF(dot.center().x(), dot.bottom() + 20));
            }
            p.setPen(active || done ? QPen(Qt::NoPen) : QPen(color(BorderStrong), 1.5));
            p.setBrush(active ? color(Primary) : done ? color(Primary).darker(160) : QColor(Qt::transparent));
            p.drawEllipse(dot);
            stepFont.setWeight(active ? QFont::DemiBold : QFont::Normal);
            p.setFont(stepFont);
            p.setPen(active || done ? color(Text) : color(TextMuted));
            p.drawText(dot, Qt::AlignCenter, done ? QString(QChar(0x2713)) : QString::number(i + 1));
            p.setPen(active ? color(Text) : color(TextMuted));
            p.drawText(QRectF(dot.right() + 12, y, width() - dot.right() - 12 - left, 24), Qt::AlignLeft | Qt::AlignVCenter, title);
            y += 48;
        }
    }

   private:
    QWizard* m_wizard;
};

}  // namespace

SetupWizard::SetupWizard(QWidget* parent) : QWizard(parent)
{
    setObjectName(QStringLiteral("SetupWizard"));
    setMinimumSize(640, 480);
    resize(820, 600);
    // PixelForge: classic style keeps the layout identical on every platform; the step rail and stylesheet do the rest
    setWizardStyle(QWizard::ClassicStyle);
    setOptions(QWizard::NoCancelButton | QWizard::IndependentPages | QWizard::HaveCustomButton1);
    auto* rail = new SetupStepRail(this);
    setSideWidget(rail);
    connect(this, &QWizard::currentIdChanged, rail, qOverload<>(&QWidget::update));
    // Connect the refresh button once; it is only shown on pages that want it
    connect(button(QWizard::CustomButton1), &QAbstractButton::clicked, this, [this]() {
        if (auto* basePage = getCurrentBasePage()) {
            basePage->refresh();
        }
    });

    retranslate();

    connect(this, &QWizard::currentIdChanged, this, &SetupWizard::pageChanged);
}

void SetupWizard::retranslate()
{
    setButtonText(QWizard::NextButton, tr("&Continue"));
    setButtonText(QWizard::BackButton, tr("&Back"));
    setButtonText(QWizard::FinishButton, tr("&Get started"));
    setButtonText(QWizard::CustomButton1, tr("&Refresh"));
    setWindowTitle(tr("%1 Quick Setup").arg(BuildConfig.LAUNCHER_DISPLAYNAME));
}

BaseWizardPage* SetupWizard::getBasePage(int id)
{
    if (id == -1)
        return nullptr;
    auto pagePtr = page(id);
    if (!pagePtr)
        return nullptr;
    return dynamic_cast<BaseWizardPage*>(pagePtr);
}

BaseWizardPage* SetupWizard::getCurrentBasePage()
{
    return getBasePage(currentId());
}

void SetupWizard::pageChanged(int id)
{
    auto basePagePtr = getBasePage(id);
    if (!basePagePtr) {
        return;
    }
    if (basePagePtr->wantsRefreshButton()) {
        setButtonLayout({ QWizard::CustomButton1, QWizard::Stretch, QWizard::BackButton, QWizard::NextButton, QWizard::FinishButton });
    } else {
        setButtonLayout({ QWizard::Stretch, QWizard::BackButton, QWizard::NextButton, QWizard::FinishButton });
    }
}

void SetupWizard::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange) {
        retranslate();
    }
    QWizard::changeEvent(event);
}

SetupWizard::~SetupWizard() {}
