#ifndef TBB_ADAPTIVE_WRAPPER_H_
#define TBB_ADAPTIVE_WRAPPER_H_

#include <oneapi/tbb/parallel_for.h>
#include <oneapi/tbb/blocked_range.h>
#include <oneapi/tbb/task_arena.h>
#include <iterator>

/**
 * @class TbbAdaptiveWrapper
 * @ingroup weaver_parallelization
 * @brief Runs a loop sequentially or with oneTBB depending on how much work it has.
 *
 * Starting tasks has a cost, so small ranges are faster on one thread. The
 * wrapper compares the range size with `max_concurrency() * crossoverPerThread`
 * and selects the matching callback.
 *
 * @verbatim embed:rst:leading-asterisk
 * See :ref:`parallelization-guide` for how the crossover is measured.
 * @endverbatim
 */
class TbbAdaptiveWrapper
{
public:
    /**
     * @brief Runs `parOp` if the range is large enough, otherwise `seqOp`.
     *
     * The range `[startIndex, endIndex)` is clamped to the container size, and an
     * empty range returns immediately. The parallel branch is chosen when the
     * range holds at least `activeThreads * crossoverPerThread` elements and the
     * current arena has more than one thread. Both callbacks must perform the
     * same operation, and the call returns only after the chosen one finishes.
     *
     * @tparam Container Indexable container exposing `size()`.
     * @tparam SeqOp Callable `(Container&, size_t start, size_t end)` for sequential execution.
     * @tparam ParOp Callable `(Container&, size_t start, size_t end)` for parallel execution.
     * @param container Container being processed.
     * @param startIndex First index of the range.
     * @param endIndex One past the last index of the range.
     * @param crossoverPerThread Elements per arena thread from which the parallel branch is used
     *        (obtained with the crossover benchmark).
     * @param seqOp Sequential implementation.
     * @param parOp Parallel implementation, normally based on `tbb::parallel_for`.
     */
    template <typename Container, typename SeqOp, typename ParOp>
    static void Execute(Container& container, size_t startIndex, size_t endIndex, double crossoverPerThread, SeqOp seqOp, ParOp parOp)
    {
        // Salvaguarda: si los índices son inválidos o el rango es vacío, terminar inmediatamente
        if (startIndex >= endIndex || startIndex >= container.size()) {
            return;
        }

        // Ajustar el extremo final en caso de desbordamiento respecto al tamaño real del contenedor
        if (endIndex > container.size()) {
            endIndex = container.size();
        }

        const size_t totalElements = endIndex - startIndex;

        // 1. Obtener de forma dinámica las hebras máximas asignadas al contexto de TBB
        const size_t activeThreads = static_cast<size_t>(tbb::this_task_arena::max_concurrency());

        // 2. Calcular el umbral dinámico adaptado al hardware
        const size_t dynamicCrossoverThreshold = static_cast<size_t>(activeThreads * crossoverPerThread);

        // 3. Toma de decisión de baja latencia
        if (totalElements >= dynamicCrossoverThreshold && activeThreads > 1)
        {
            // La carga de trabajo justifica el paralelismo
            parOp(container, startIndex, endIndex);
        }
        else
        {
            // Ejecución secuencial óptima para evitar overhead
            seqOp(container, startIndex, endIndex);
        }
    }
};

#endif // TBB_ADAPTIVE_WRAPPER_H_
