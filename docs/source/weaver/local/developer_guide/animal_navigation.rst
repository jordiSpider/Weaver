.. _animal-navigation-guide:

=================
Animal navigation
=================

Animal navigation connects ecological destination selection to movement through
continuous space. Its baseline implementation separates destination ranking,
route selection, planning, costs and route following. These components can be
replaced independently; the defaults are not the only possible navigation
strategy.

The navigation core depends on ``NavigationEnvironment`` and ``NavigationCell``
rather than a particular map structure. ``Map`` and ``TerrainCell`` implement
these contracts; a different representation can provide its own implementations.
This abstraction does not automatically integrate navigation into every animal or
map: the surrounding movement lifecycle and map-specific geometry must also be
implemented. The current simulation integration uses a spatial-tree map.

This page describes the current implementation and its extension points. The
:ref:`animal navigation API <reference-api-animal-navigation>` contains the
Doxygen-generated interfaces, implementations and data types.

Responsibilities and movement lifecycle
=======================================

In the current movement integration, the animal's decision logic evaluates
nearby cells, including edibility, predation risk, conspecific biomass and
applicable reproductive neighbors. It retains responsibility for ecological
evaluation; navigation ranks the resulting candidates, finds a reachable
destination and follows a route. The integration performs these steps:

#. ``DestinationSelectionPolicy`` orders the evaluated candidates. The default
   ``RandomizedCandidateSelectionPolicy`` preserves the order of strictly
   preferred candidates and randomizes ties.
#. The animal samples points in each candidate's effective area. If a candidate
   lies only partially within the animal's scope area, the two areas are
   intersected before sampling: points in the candidate but outside the scope
   area are not valid destinations. The animal checks each sampled point for
   traversability with its current body section and creates at most one
   ``RouteGoal`` per resulting cell. Sampling is bounded, so failure to sample
   a goal does not prove that the entire area is inaccessible. A valid sampled
   point is not necessarily reachable until route search has been performed.
#. ``RoutePlanner`` searches for reachable goals using ``RouteCostPolicy``;
   ``RouteDestinationSelectionPolicy`` chooses among them. By default,
   ``CandidatePriorityRouteSelectionPolicy`` selects the lowest numeric
   priority, using route cost to break ties. If no goal can be selected, the
   route is cleared and the animal remains at its current position.
#. The selected goal becomes the target, and ``AnimalNavigation`` retains the
   ``NavigationRoute`` and progress index. On each movement attempt,
   ``RouteFollowingPolicy`` proposes a position and cell using the remaining
   distance and the current body section.
#. When a route is reported blocked, ``AnimalNavigation`` attempts to replan
   once to the existing destination and follow the new route. If it remains
   blocked, the route is cleared and the animal stays in its current cell.
   Otherwise the animal updates its position or migrates to the proposed cell.

The movement budget is the search-area radius minus the distance already
travelled in the current movement period. The default
``WaypointRouteFollowingPolicy`` moves toward at most one waypoint per attempt,
or partway toward it if the budget is insufficient. Animal movement accounts
for distance travelled, destination state, migration and optional output.

Obstacles and route candidates
==============================

The planner does not need to know how the map stores obstacles. It uses
``NavigationEnvironment`` to obtain candidate positions, locate cells and check
whether a position or an entire segment is traversable for the animal. In
particular, ``RouteCandidateGenerator`` delegates candidate generation to the
provided environment. The following describes the **current obstacle geometry
and candidate-generation implementation**; a different environment may use a
different representation or algorithm while fulfilling the same contract.
Generating obstacles and placing animals on the map are outside this page's
scope.

The process can be summarized as:

.. code-block:: text

   Occupied cells -> Exposed boundary segments -> Endpoint arcs
                  -> Candidate filtering -> Graph nodes -> Valid connections

Body clearance
--------------

The current geometry treats the animal as a disk centered at its continuous
position. Its radius :math:`r` is **half** the supplied body-section value.
The current movement integration obtains this value from
``getPoreUsePerInstar(getInstar())`` for both planning and movement.

A valid position must leave sufficient clearance for that disk from obstacles
and the map boundary. Thinking of obstacles as surrounded by a forbidden
clearance zone helps visualize this constraint: the animal's *center* cannot
enter a zone where its body would overlap an obstacle. A point in a free cell
is therefore not automatically valid, and a passage usable by a small animal
may be too narrow for a larger one. The implementation checks the actual
geometry rather than relying on a drawn clearance zone.

.. figure:: ../_static/images/animal_navigation/navigation_clearance_valid.svg
   :alt: A blue animal disk whose center is outside the yellow clearance zone around a red obstacle.
   :align: center

   **Valid position.** The animal's center is outside the clearance zone, so
   its body does not overlap the obstacle.

.. figure:: ../_static/images/animal_navigation/navigation_clearance_invalid.svg
   :alt: A blue animal disk whose center is inside the yellow clearance zone and whose body overlaps a red obstacle.
   :align: center

   **Invalid position.** The center is inside the clearance zone: although the
   center is outside the obstacle, the animal's body overlaps it, so the
   position is not traversable for this animal.

In both figures, red represents the obstacle, yellow the clearance zone for the
illustrated animal, and blue the animal's body; the dark dot marks its center.
The width of the clearance zone depends on the animal's radius.

From obstacle boundary to candidates
------------------------------------

#. **Extract exposed boundaries.** Occupied cells are marked as obstacles.
   Boundaries between an obstacle and free space are identified; shared edges
   between adjacent obstacle cells are not exposed. Consecutive collinear
   boundaries with the obstacle on the same side are combined into segments.
   Each segment has two endpoints and an identified free side.

   .. figure:: ../_static/images/animal_navigation/navigation_obstacle_boundary.svg
      :alt: Adjacent obstacle cells with their exterior boundary segments highlighted and internal shared edges dashed.
      :align: center

      The gold lines show the four exposed segments of this rectangular
      obstacle; the dark dots mark their endpoints. Dashed internal edges do
      not become boundary segments.

#. **Sample around endpoints.** For each endpoint, the implementation samples
   a semicircle on the segment's free side. Samples are evenly spaced at
   11.25-degree intervals: 17 positions per endpoint and segment, including
   both ends of the semicircle. Adjacent segments can contribute samples around
   the same corner. Positions on the semicircle are proposals, not yet
   guaranteed to be traversable.

   .. figure:: ../_static/images/animal_navigation/navigation_endpoint_sampling.svg
      :alt: A semicircle of proposed points around each endpoint of an obstacle boundary segment, on its free side.
      :align: center

      Sampling for one highlighted segment. Blue dots are proposed positions
      before filtering; the dark dots are the segment endpoints. Other segments
      also contribute proposals, and some shown here will be rejected because
      the animal would overlap the obstacle.

#. **Provide clearance around corners.** The sampling radius :math:`R` is
   slightly greater than :math:`r`, not simply equal to it. With an angular
   step :math:`\Delta\theta = 11.25^\circ`, the implementation uses
   :math:`R = r / \cos(\Delta\theta / 2) + \varepsilon`, where
   :math:`\varepsilon` is a small scale-dependent tolerance. This offset
   helps the straight chord between adjacent samples clear the corner instead
   of cutting inside the animal's radius. It does **not** make every possible
   connection safe: the whole segment is checked separately.
#. **Filter proposals.** Discard samples outside the map or failing the
   point-traversability check, including those too close to another obstacle
   or the map boundary. Sort the remaining positions and remove exact
   duplicates. The planner also requires a cell for each candidate and checks
   its traversability before adding it to the search.

These positions are possible *intermediate* route points around obstacles,
not ecological destinations and not necessarily points the animal will visit.
Only some of them may be needed in the chosen route. Sampling is finite, so
the resulting graph is an approximation, not an exhaustive set of all paths.

From candidates to graph
------------------------

For the default planner, graph nodes comprise the animal's current position,
one or more valid goal positions, and the valid intermediate candidates from
the environment. In a multi-goal search, goals at the same continuous position
share a node. Each node represents a position of the animal's **center**, not
an obstacle vertex or a whole cell.

During search, a pair of nodes can be connected only if the entire straight
segment between them is traversable for the animal's body section, and the
transition cost is finite and non-negative. In particular, two individually
valid points do not guarantee a valid connection: the animal's disk could
still intersect an obstacle between them. The planner tests connections as it
explores the graph; it does not need to store every edge in advance.

For example, when a direct segment from start ``S`` to goal ``G`` crosses an
obstacle, a route can instead pass through candidates ``A`` and ``B`` around
it, provided **each** segment passes the clearance check:

.. figure:: ../_static/images/animal_navigation/navigation_candidates_graph.svg
   :alt: A blocked direct connection from S to G crosses an obstacle, while a possible route connects S, A, B and G around it.
   :align: center

   The dashed segment crosses the obstacle and is blocked. The solid segments
   illustrate a possible route through intermediate candidates.

The illustration is conceptual: the actual candidates and accepted connections
depend on the geometry, body section and collision checks, and the chosen route
depends on the cost and goal-selection policies. Without obstacle candidates,
a direct start-to-goal connection can still be considered if traversable.

Changing body section over time
-------------------------------

Obstacle boundary geometry can be cached independently of the animal, but
candidate positions depend on the supplied body section. The default planner
requests them when it constructs a search graph, using the value supplied for
that animal at that time; they are not a single set of waypoints shared for
the entire simulation. A change of instar can therefore change the clearance
required on later planning and movement attempts. Existing routes are checked
against the current section when followed and replanned if blocked; candidates
are not regenerated on every movement attempt unless a new search is needed.

The following figures show the same corridor and animal at two different body
sections. Red represents obstacles, blue the animal's body, and the dot its
center; the dashed arrow indicates the intended direction of travel.

.. figure:: ../_static/images/animal_navigation/navigation_corridor_passable.svg
   :alt: A small animal fits between two obstacles and can pass through the corridor.
   :align: center

   **Passable corridor.** The animal's diameter is smaller than the available
   width, leaving clearance on both sides.

.. figure:: ../_static/images/animal_navigation/navigation_corridor_blocked.svg
   :alt: A larger animal overlaps the same two obstacles and cannot pass through the corridor.
   :align: center

   **Blocked corridor.** After the body section increases, the animal's
   diameter exceeds the same corridor width. Its body would overlap the
   obstacles, so the passage is no longer traversable for it.

Search and route following
==========================

The default ``AStarRoutePlanner`` builds a visibility graph from the current
position, valid goals and obstacle-related candidates. It accepts a graph edge
only when the complete segment is traversable for the animal, not merely when
its endpoints are valid. The single-goal operation uses A* with the configured
cost and heuristic. The multi-goal operation uses Dijkstra search to determine
reachable goals and their least costs before applying the goal selection policy.
The default ``EuclideanRouteCostPolicy`` uses distances between exact
continuous positions. The resulting ``NavigationRoute`` stores ordered
``NavigationWaypoint`` positions with their discrete cells; an empty route
represents failure.

During following, the map is consulted again for the next waypoint and its
segment, including partial movement. This protects against changes to the map
or body section since planning. The finite set of sampled candidates defines
the graph searched by the default planner: an empty result means no route was
found in that graph, not a proof that no continuous route exists.

Extending navigation
====================

``AnimalNavigation`` owns one animal's policies and route progress. Install a
non-null implementation through its setters, or through setters exposed by the
animal integration. Every successful policy replacement clears the stored
route; null pointers are ignored. Arrange for a new plan before relying on the
changed policy. The interfaces are documented in the
:ref:`navigation API <reference-api-animal-navigation>`.

* **Destination ranking:** implement ``DestinationSelectionPolicy::rankCandidates``
  to return candidate indices in preference order using the supplied comparator.
  This controls ecological candidate ordering, not route feasibility.
* **Goal selection:** implement ``RouteDestinationSelectionPolicy::selectGoal``
  to choose an index from the reachable goals, using their priorities and route
  costs. The planner verifies that the choice is reachable.
* **Costs:** implement both cell-based ``RouteCostPolicy`` methods; override
  the position-aware overloads when costs depend on exact coordinates. Otherwise
  those overloads delegate to the cell-based methods. Use finite, non-negative
  transition costs and compatible units for the heuristic; for optimal A*
  results the heuristic must not overestimate remaining cost.
* **Planning:** implement both ``RoutePlanner`` operations for a specific goal
  and for the best reachable goal. Honor the supplied environment, body section,
  cost and selection policies, and return a usable ordered route or an empty
  route on failure. The first waypoint is the current position; following begins
  at the next waypoint.
* **Following:** implement ``RouteFollowingPolicy::advance`` to respect the
  remaining distance and traversability, and return the proposed cell, position,
  progress index and destination/blocked flags. Reporting a blocked route
  invokes the coordinator's replan-once behavior.
* **Environment and geometry:** implement ``NavigationEnvironment`` and
  ``NavigationCell`` for a different map representation. Candidate generation
  and point/segment collision checks are environment operations;
  ``RouteCandidateGenerator`` and ``RouteCollisionValidator`` delegate to
  them and are not independently injected policies. A different planner can
  also use a different search or candidate-generation approach.

A strategy requiring a different lifecycle or additional state may need changes
beyond the existing policies. Consider whether extending the current interfaces
or introducing a separate abstraction best fits the strategy, while keeping
strategy-specific logic cohesive. Document its assumptions, route invalidation,
failure behavior and movement-budget semantics, and test it with changing body
sections, blocked routes and maps both with and without obstacles.
