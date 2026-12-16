
#pragma once

#include <functional>
#include <mutex>
#include <string>

/**
 * @namespace LogManager
 * @brief Channel through which the model reports messages without knowing the view.
 *
 * The view installs a handler with setHandler(); the model calls emit(),
 * emitWarning() or emitError(), possibly from several oneTBB threads at once.
 * The handler is invoked on the calling thread and is not synchronized by
 * this namespace, so it must be thread-safe (the GUI handler only pushes into
 * a SafeQueue).
 *
 * @verbatim embed:rst:leading-asterisk
 * See :ref:`parallelization-gui-log` for the GUI message flow.
 * @endverbatim
 */
namespace LogManager {
    // Definición de códigos ANSI estándar
    inline const std::string RESET = "\033[0m";
    inline const std::string RED = "\033[31m"; // Errores
    inline const std::string GREEN = "\033[32m"; // Simulación (Información)
    inline const std::string CYAN = "\033[36m"; // IO / Disco
    inline const std::string YELLOW = "\033[33m"; // Advertencias


    enum class Subsystem : unsigned char {
        Simulation,
        IO
    };

    /**
     * @brief One message together with the metadata the view uses to format it.
     * @ingroup weaver_parallelization
     */
    struct LogMessage {
        std::string message;
        bool is_error = false;
        bool ignore_silent = false;
        Subsystem subsystem = Subsystem::Simulation;
        bool is_warning = false;
    };

    /** @brief Callback that receives every emitted message. */
    using LogHandler = std::function<void(const LogMessage&)>;

    /** @brief Handler currently installed by the view. */
    inline LogHandler handler;

    /**
     * @brief Installs the handler that receives all later messages.
     * @ingroup weaver_parallelization
     * @param newHandler Callback invoked on the thread that emits the message.
     */
    inline void setHandler(LogHandler newHandler) {
        handler = std::move(newHandler);
    }

    // Métodos globales que usará el Modelo (No conocen a la Vista)
    /**
     * @brief Emits an informational message.
     * @ingroup weaver_parallelization
     * @param msg Message text.
     * @param ignore_silent If true, the GUI shows it even when verbose output is off.
     * @param sub Subsystem that produced it.
     */
    inline void emit(std::string msg, bool ignore_silent = false, Subsystem sub = Subsystem::Simulation) {
        handler(LogMessage{ std::move(msg), false, ignore_silent, sub });
    }

    /**
     * @brief Emits an error message.
     * @ingroup weaver_parallelization
     * @param msg Message text.
     * @param ignore_silent If true, the GUI shows it even when verbose output is off.
     * @param sub Subsystem that produced it.
     */
    inline void emitError(std::string msg, bool ignore_silent = false, Subsystem sub = Subsystem::Simulation) {
        handler(LogMessage{ std::move(msg), true, ignore_silent, sub });
    }

    /**
     * @brief Emits a warning message.
     * @ingroup weaver_parallelization
     * @param msg Message text.
     * @param ignore_silent If true, the GUI shows it even when verbose output is off.
     * @param sub Subsystem that produced it.
     */
    inline void emitWarning(std::string msg, bool ignore_silent = false, Subsystem sub = Subsystem::Simulation) {
        handler(LogMessage{ std::move(msg), false, ignore_silent, sub, true });
    }
}
