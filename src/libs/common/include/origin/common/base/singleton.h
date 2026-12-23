/**
 * @file singleton.h
 * @brief SingletonBase 单例基类。
 */
#ifndef COMMON_BASE_SINGLETON_H
#define COMMON_BASE_SINGLETON_H

#ifndef INST
#define INST(CLASS_NAME) CLASS_NAME::instance()
#endif  // INST

/**
 * @class SingletonBase
 * @brief 单例基类（头文件内联实现）。
 *
 * 注意：`instance()` 是头文件内联模板，每个 DLL/共享库都会各自实例化一份
 * `static T`，跨 DLL 无法共享同一实例。需要进程级共享的导出单例（如
 * `origin::debug::DebugLogger`）不要继承本类，应把 `instance()` 声明在头文件、
 * 定义放到导出库的 cpp 中。本类仅适用于单个模块内部使用的单例。
 */
namespace origin::common::base {
template <typename T>
class SingletonBase {
public:
    static T& instance()
    {
        static T instance;
        return instance;
    };

    SingletonBase(const SingletonBase&) = delete;
    SingletonBase& operator=(const SingletonBase&) = delete;

protected:
    SingletonBase() = default;
    virtual ~SingletonBase() = default;
};
}  // namespace origin::common::base
#endif  // COMMON_BASE_SINGLETON_H
