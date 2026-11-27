#pragma once
#include <chrono>
#include <filesystem>
#include <vector>
#include <QtQml/qqmlregistration.h>
#include <QScopeGuard>
#include "TaskBase.h"
#include "DAQFamily/DAQFrames.h"

// 蛇形四轴：页面持世界角输入，协程生成 Collector 并直接表达编排。
class SnakeTask final : public TaskBase
{
    Q_OBJECT
    QML_ELEMENT
    QML_ATTACHED(SnakeTask)
    QML_UNCREATABLE("由对应 QML 官邸创建和拥有")
public:
    static SnakeTask *qmlAttachedProperties(QObject *owner) { return new SnakeTask(owner); }
    explicit SnakeTask(QObject *parent) : TaskBase(parent) {}
    ~SnakeTask() override { cancelRun(); }
    [[nodiscard]] QString displayName() const override { return QStringLiteral("蛇形四轴"); }
    [[nodiscard]] QString subtitle() const override { return QStringLiteral("往返循环"); }
    [[nodiscard]] int beamCount() const noexcept override { return WindProfile::kBeams; }
private:
    DeviceCoro run(std::shared_ptr<DeviceLock> lock, DeviceCoro::DeviceList, GMBFamily &gimbal, const Cards cards,
                   std::vector<Target> targets,
                   const RunAwaiter<DAQFamily>::Params prepared, std::optional<std::filesystem::path> saveRoot) override
    {
        if (!lock) co_return;
        const auto completion = qScopeGuard([this] {
            QMetaObject::invokeMethod(this, &SnakeTask::refreshRunState, Qt::QueuedConnection);
        });
        auto sessionTime = beginSession();
        {
            const auto moved = co_await moveTo(lock, gimbal, targets[0], 0);
            if (moved.empty())
            {
                Q_EMIT logMessage("转台 失败 / 设备断开 / 任务停止");
                co_return;
            }
            const auto framed = co_await acquireAt(lock, gimbal, cards, moved, 0, prepared, saveRoot, sessionTime, false);
            if (framed.empty())
            {
                Q_EMIT logMessage("采集卡 失败 / 设备断开 / 任务停止");
                co_return;
            }
            completeBeam();
        }
        constexpr int last = WindProfile::kBeams - 1;
        for (;;)
        {
            for (int beam = 1; beam <= last; ++beam)
            {
                const auto moved = co_await moveTo(lock, gimbal, targets[beam], beam);
                if (moved.empty())
                {
                    Q_EMIT logMessage("转台 失败 / 设备断开 / 任务停止");
                    co_return;
                }
                const auto framed = co_await acquireAt(lock, gimbal, cards, moved, beam, prepared, saveRoot, sessionTime, beam == last);
                if (framed.empty())
                {
                    Q_EMIT logMessage("采集卡 失败 / 设备断开 / 任务停止");
                    co_return;
                }
                completeBeam();
            }
            sessionTime = std::chrono::system_clock::now();

            for (int beam = last - 1; beam >= 0; --beam)
            {
                const auto moved = co_await moveTo(lock, gimbal, targets[beam], beam);
                if (moved.empty())
                {
                    Q_EMIT logMessage("转台 失败 / 设备断开 / 任务停止");
                    co_return;
                }
                const auto framed = co_await acquireAt(lock, gimbal, cards, moved, beam, prepared, saveRoot, sessionTime, beam == 0);
                if (framed.empty())
                {
                    Q_EMIT logMessage("采集卡 失败 / 设备断开 / 任务停止");
                    co_return;
                }
                completeBeam();
            }
            sessionTime = std::chrono::system_clock::now();
        }
    }
};
