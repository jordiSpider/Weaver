#pragma once

#include <oneapi/tbb/global_control.h>
#include <oneapi/tbb/task_arena.h>
#include <oneapi/tbb/task_group.h>
#include <oneapi/tbb/task_scheduler_observer.h>
#include <oneapi/tbb/parallel_for.h>
#include <string>
#include <atomic>
#include <thread>
#include <algorithm>
#include <memory>

#include "Exceptions/LineInfoException.h"

#if defined(_WIN32)
#include <windows.h>
#elif defined(__linux__)
#include <sys/prctl.h>
#endif

/**
 * @file TbbManager.h
 * @brief Global oneTBB configuration shared by the CLI and GUI.
 */

/**
 * @namespace TbbManager
 * @brief Creates and names the oneTBB arena in which the simulation runs.
 *
 * @verbatim embed:rst:leading-asterisk
 * See :ref:`parallelization-guide` for how the CLI and GUI use it.
 * @endverbatim
 */
namespace TbbManager {

    /**
     * @brief Names every thread that enters an observed arena for debugging.
     * @ingroup weaver_parallelization
     *
     * Worker threads are named `<prefix>_<index>`. The calling thread that
     * participates in the arena at index one is named `Main_IO_Worker`. The
     * name is only a label; it does not give the thread a special role.
     * Names are set with `SetThreadDescription` on Windows and `prctl` on
     * Linux (truncated to 15 characters); other platforms are not named.
     */
    class NamedObserver : public tbb::task_scheduler_observer {
    private:
        std::string prefijo;

    public:
        /**
         * @brief Starts observing an arena.
         * @param arena Arena whose threads will be named.
         * @param p Prefix used for worker thread names.
         */
        NamedObserver(tbb::task_arena& arena, std::string p)
            : tbb::task_scheduler_observer(arena), prefijo(p)
        {
            observe(true);
        }

        NamedObserver(const NamedObserver&) = delete;
        NamedObserver& operator=(const NamedObserver&) = delete;
        NamedObserver(NamedObserver&&) = delete;
        NamedObserver& operator=(NamedObserver&&) = delete;

        ~NamedObserver() {
            observe(false);
        }

        /**
         * @brief Names the current thread when it enters the arena.
         * @param is_worker True for a oneTBB worker, false for a thread that
         *        joined the arena from outside.
         */
        void on_scheduler_entry(bool is_worker) override {
            int id = tbb::this_task_arena::current_thread_index() + 1;
            std::string name;

            // Corrección de nombres: Si el índice es 1 y NO es un hilo worker puro de TBB,
            // significa que es nuestro hilo principal ayudando en la arena.
            if (id == 1 && !is_worker) {
                name = "Main_IO_Worker";
            }
            else {
                name = prefijo + "_" + std::to_string(id);
            }

#if defined(_WIN32)
            std::wstring wname(name.begin(), name.end());
            SetThreadDescription(GetCurrentThread(), wname.c_str());
#elif defined(__linux__)
            if (name.length() > 15) name = name.substr(0, 15);
            prctl(PR_SET_NAME, name.c_str(), 0, 0, 0);
#endif
        }
    };

    /** @brief Logical cores reported by the system, with a minimum of one.
     *  @ingroup weaver_parallelization */
    inline const unsigned int hardware_cores = std::max(1u, std::thread::hardware_concurrency());
    /** @brief Global oneTBB limit on the parallelism allowed in the process.
     *  @ingroup weaver_parallelization */
    inline std::unique_ptr<tbb::global_control> global_pool = nullptr;

    /** @brief Concurrency of #simulation_arena (the total minus any slot reserved for the UI).
     *  @ingroup weaver_parallelization */
    inline unsigned int simulation_threads = 1u;
    /** @brief Arena in which the model runs; entered with `execute()` by the CLI and by the GUI simulation thread.
     *  @ingroup weaver_parallelization */
    inline std::unique_ptr<tbb::task_arena> simulation_arena = nullptr;
    /** @brief Observer that names the arena's threads.
     *  @ingroup weaver_parallelization */
    inline std::unique_ptr<NamedObserver> sim_namer = nullptr;
    /** @brief Flag for the running state of the simulation.
     *  @ingroup weaver_parallelization */
    inline std::atomic<bool> is_simulation_running{ true };

    inline void shutdown_pool();

    /**
     * @brief Creates the global limit, the simulation arena and its observer.
     * @ingroup weaver_parallelization
     * @param user_requested_threads Requested thread count; zero or a value above
     *        #hardware_cores selects #hardware_cores.
     * @param reserveOneThreadForUI If true, the arena receives one thread fewer
     *        than the capped total so the GUI thread keeps a slot. This is an
     *        accounting limit, not CPU affinity.
     * @throws LineInfoException If a UI slot is reserved and fewer than two
     *         threads are available.
     */
    inline void configure_pool(unsigned int user_requested_threads, bool reserveOneThreadForUI = false) {
        // Release any previous configuration in the right order before creating a new one.
        shutdown_pool();

        unsigned int max_allowed_threads = hardware_cores;
        if (user_requested_threads > 0) {
            max_allowed_threads = std::min(hardware_cores, user_requested_threads);
        }

        if (reserveOneThreadForUI && max_allowed_threads < 2) {
            throwLineInfoException("At least 2 threads are required when reserving one thread for UI.");
        }

        // Establecemos el control global con el número total de hilos lógicos (8 en tu máquina)
        global_pool = std::make_unique<tbb::global_control>(
            tbb::global_control::max_allowed_parallelism,
            max_allowed_threads
        );

        simulation_threads = reserveOneThreadForUI ? (max_allowed_threads - 1u) : max_allowed_threads;

        simulation_arena = std::make_unique<tbb::task_arena>(simulation_threads);
        sim_namer = std::make_unique<NamedObserver>(*simulation_arena, "Sim_Worker");
    }

    /**
     * @brief Runs a trivial parallel loop so the arena's threads start and are named.
     * @ingroup weaver_parallelization
     *
     * Does nothing if #configure_pool has not created the arena.
     */
    inline void initialize_and_name_pool() {
        if (simulation_arena) {
            simulation_arena->execute([]() {
                tbb::parallel_for(0, 100, [](int) {});
                });
        }
    }

    /**
     * @brief Releases the observer, the arena and the global limit, in that order.
     * @ingroup weaver_parallelization
     *
     * Must run while oneTBB is still fully alive, that is, before `main` returns.
     * Leaving these globals to be destroyed by `exit()` runs their destructors
     * after oneTBB's own static state may already be gone, which crashes in
     * `tbb::detail::r1::destroy(global_control&)`. Safe to call more than once.
     */
    inline void shutdown_pool() {
        if (sim_namer) {
            sim_namer->observe(false);
        }
        sim_namer.reset();
        simulation_arena.reset();
        global_pool.reset();
    }

    /**
     * @brief Calls #shutdown_pool when it goes out of scope.
     * @ingroup weaver_parallelization
     *
     * Declare one at the top of `main` so the pool is released on every exit path.
     */
    struct ShutdownGuard {
        ShutdownGuard() = default;
        ShutdownGuard(const ShutdownGuard&) = delete;
        ShutdownGuard& operator=(const ShutdownGuard&) = delete;
        ~ShutdownGuard() { shutdown_pool(); }
    };
}
