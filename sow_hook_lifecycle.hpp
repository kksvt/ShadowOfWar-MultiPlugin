#pragma once
#include <array>
#include <cstddef>

namespace sow::lifecycle
{
template <class Context> struct Step
{
    const char *name;
    bool (*install)(Context &);
    bool (*remove)();
    bool required = false;
    bool (*enabled)(const Context &) = nullptr;
};

// Providers precede their consumers. Track attempts, including failed partial
// installs. Never unload a provider while a later consumer still needs cleanup.
template <class Context, std::size_t N> class Registry
{
  public:
    using Reporter = void (*)(const char *, const char *) noexcept;
    explicit Registry(const std::array<Step<Context>, N> &steps, Reporter report)
        : steps_(steps), report_(report)
    {
    }
    bool AnyActive() const noexcept
    {
        for (bool active : active_)
            if (active)
                return true;
        return false;
    }
    bool Install(Context &context)
    {
        if (AnyActive())
            return complete_;
        for (std::size_t i = 0; i < N; ++i)
        {
            const auto &step = steps_[i];
            if (step.enabled && !step.enabled(context))
                continue;
            active_[i] = true;
            bool ok = false;
            try
            {
                ok = step.install(context);
            }
            catch (...)
            {
            }
            if (ok)
                continue;
            report_(step.name, "install failed");
            // Optional failures are isolated only after their partial state
            // was removed successfully. Otherwise preserve earlier providers.
            if (!RemoveOne(i))
                return false;
            if (step.required)
            {
                Remove();
                return false;
            }
        }
        complete_ = true;
        return true;
    }
    bool Remove()
    {
        complete_ = false;
        for (std::size_t i = N; i > 0; --i)
            if (active_[i - 1] && !RemoveOne(i - 1))
                return false;
        return true;
    }

  private:
    bool RemoveOne(std::size_t i)
    {
        bool ok = false;
        try
        {
            ok = steps_[i].remove();
        }
        catch (...)
        {
        }
        if (!ok)
        {
            report_(steps_[i].name, "cleanup failed; providers retained; retry shutdown");
            return false;
        }
        active_[i] = false;
        return true;
    }
    const std::array<Step<Context>, N> &steps_;
    Reporter report_;
    std::array<bool, N> active_{};
    bool complete_ = false;
};
} // namespace sow::lifecycle
