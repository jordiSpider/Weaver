mod_movement_analysis_server <- function(id, results_directory) {
	mod_spatial_analysis_server(id, results_directory)
}

mod_spatial_analysis_server <- function(id, results_directory) {
  moduleServer(id, function(input, output, session) {
	cell_records <- reactive({
	  output_frame <- cell_output_frame()
	  if (!is.null(output_frame$error)) {
		return(list(error = output_frame$error))
	  }
	  cell_file <- file.path(
		results_directory,
		"cells_each_day",
		sprintf("cells_day_%010d.txt", output_frame$time_step)
	  )
	  if (!file.exists(cell_file)) {
		return(list(error = paste(
		  sprintf("Cell records for time step %d were not found.", output_frame$time_step),
		  "Rerun the simulation with saveCellsEachDay enabled; use recordEach = 1 to save every time step.",
		  paste("Expected file:", cell_file)
		)))
	  }

	  records <- tryCatch(
		read.delim(
		  cell_file,
		  header = TRUE,
		  sep = "\t",
		  check.names = FALSE,
		  stringsAsFactors = FALSE,
		  colClasses = "character",
		  quote = "",
		  comment.char = ""
		),
		error = function(error) error
	  )
	  if (inherits(records, "error")) {
		return(list(error = paste("Unable to read simulation cell file:", conditionMessage(records))))
	  }
	  if (nrow(records) == 0L) {
		return(list(error = "The simulation cell file contains no cell records."))
	  }

	  column_names <- tolower(trimws(names(records)))
	  required_columns <- match(c("x", "y", "obstacle"), column_names)
	  if (anyNA(required_columns)) {
		return(list(error = "The simulation cell file must contain X, Y and obstacle columns."))
	  }

	  available_mass_columns <- grep("_available_dry_mass$", column_names)
	  obstacle_column <- required_columns[[3L]]
	  if (length(available_mass_columns) > 0L && any(available_mass_columns <= obstacle_column + 1L)) {
		return(list(error = "The resource columns in the simulation cell file are incomplete."))
	  }
	  resource_species <- if (length(available_mass_columns) > 0L) {
		names(records)[available_mass_columns - 1L]
	  } else {
		character(0)
	  }
	  resource_mass_columns <- available_mass_columns - 1L
	  final_resource_column <- if (length(available_mass_columns) > 0L) max(available_mass_columns) else obstacle_column
	  first_animal_species_column <- final_resource_column + 1L
	  animal_species <- if (first_animal_species_column <= ncol(records)) {
		names(records)[seq.int(first_animal_species_column, ncol(records))]
	  } else {
		character(0)
	  }

	  x <- suppressWarnings(as.numeric(records[[required_columns[[1L]]]]))
	  y <- suppressWarnings(as.numeric(records[[required_columns[[2L]]]]))
	  obstacle <- suppressWarnings(as.numeric(records[[required_columns[[3L]]]]))
	  coordinates_are_valid <- all(is.finite(x)) && all(is.finite(y)) &&
		all(x >= 0) && all(y >= 0) && all(x < .Machine$integer.max) && all(y < .Machine$integer.max) &&
		all(x == floor(x)) && all(y == floor(y))
	  if (!coordinates_are_valid) {
		return(list(error = "The simulation cell file contains invalid X/Y cell coordinates."))
	  }
	  if (anyNA(obstacle) || any(!is.finite(obstacle)) || any(!obstacle %in% c(0, 1))) {
		return(list(error = "The obstacle column must contain only 0 or 1 values."))
	  }
	  if (anyDuplicated(data.frame(x = x, y = y))) {
		return(list(error = "The simulation cell file contains duplicate X/Y cell coordinates."))
	  }

	  resource_presence <- matrix(FALSE, nrow = nrow(records), ncol = length(resource_species))
	  resource_hover_by_species <- vector("list", length(resource_species))
	  if (length(resource_species) > 0L) {
		for (index in seq_along(resource_species)) {
		  total_mass <- suppressWarnings(as.numeric(records[[resource_mass_columns[[index]]]]))
		  available_dry_mass <- suppressWarnings(as.numeric(records[[available_mass_columns[[index]]]]))
		  if (anyNA(total_mass) || any(!is.finite(total_mass))) {
			return(list(error = sprintf("Resource mass column '%s' contains invalid values.", resource_species[[index]])))
		  }
		  if (anyNA(available_dry_mass) || any(!is.finite(available_dry_mass))) {
			return(list(error = sprintf("Available dry mass column for '%s' contains invalid values.", resource_species[[index]])))
		  }
		  resource_presence[, index] <- total_mass > 0
		  resource_hover_by_species[[index]] <- sprintf(
			"&nbsp;&nbsp;- %s<br>&nbsp;&nbsp;&nbsp;&nbsp;- Wet mass: %s<br>&nbsp;&nbsp;&nbsp;&nbsp;- Available dry mass: %s",
			resource_species[[index]],
			records[[resource_mass_columns[[index]]]],
			records[[available_mass_columns[[index]]]]
		  )
		}
	  }
	  resource_hover_labels <- vapply(seq_len(nrow(records)), function(row) {
		present_resources <- which(resource_presence[row, ])
		if (length(present_resources) == 0L) return("")
		paste(
		  vapply(present_resources, function(index) resource_hover_by_species[[index]][[row]], character(1)),
		  collapse = "<br>"
		)
	  }, character(1))
	  resource_combinations <- vapply(seq_len(nrow(records)), function(row) {
		paste(resource_species[resource_presence[row, ]], collapse = " + ")
	  }, character(1))

	  list(
		x = as.integer(x),
		y = as.integer(y),
		obstacle = as.integer(obstacle),
		resource_combination = resource_combinations,
		resource_hover_labels = resource_hover_labels,
		resource_species = resource_species,
		animal_species = animal_species,
		time_step = output_frame$time_step,
		file = cell_file
	  )
	})

	grid_data <- reactive({
	  records <- cell_records()
	  if (!is.null(records$error)) {
		return(records)
	  }

	  x_origin <- min(records$x)
	  y_origin <- min(records$y)
	  x_coordinates <- seq.int(x_origin, max(records$x))
	  y_coordinates <- seq.int(y_origin, max(records$y))
	  grid <- matrix(NA_integer_, nrow = length(y_coordinates), ncol = length(x_coordinates))
	  resource_combinations <- sort(unique(records$resource_combination[records$obstacle == 0L & nzchar(records$resource_combination)]))
	  resource_codes <- stats::setNames(seq_along(resource_combinations) + 1L, resource_combinations)
	  cell_codes <- ifelse(records$obstacle == 1L, 0L, 1L)
	  has_resources <- records$obstacle == 0L & nzchar(records$resource_combination)
	  cell_codes[has_resources] <- unname(resource_codes[records$resource_combination[has_resources]])
	  grid[cbind(records$y - y_origin + 1L, records$x - x_origin + 1L)] <- cell_codes
	  combination_colors <- if (length(resource_combinations) > 0L) {
		stats::setNames(grDevices::hcl.colors(length(resource_combinations), palette = "Dynamic"), resource_combinations)
	  } else {
		character(0)
	  }
	  category_labels <- c("Obstacle", "Free cell", resource_combinations)
	  hover_labels <- matrix(NA_character_, nrow = nrow(grid), ncol = ncol(grid))
	  recorded <- !is.na(grid)
	  hover_labels[recorded] <- category_labels[grid[recorded] + 1L]
	  resource_records <- which(records$obstacle == 0L & nzchar(records$resource_combination))
	  if (length(resource_records) > 0L) {
		resource_positions <- cbind(records$y[resource_records] - y_origin + 1L, records$x[resource_records] - x_origin + 1L)
		hover_labels[resource_positions] <- paste(
		  hover_labels[resource_positions],
		  paste0("Resource quantities (saved time step ", records$time_step, "):<br>", records$resource_hover_labels[resource_records]),
		  sep = "<br>"
		)
	  }

	  list(
		grid = grid,
		hover_labels = hover_labels,
		category_labels = category_labels,
		resource_combinations = resource_combinations,
		combination_colors = combination_colors,
		x = x_coordinates,
		y = y_coordinates,
		width = length(x_coordinates),
		height = length(y_coordinates),
		obstacle_count = sum(records$obstacle == 1L),
		free_count = sum(records$obstacle == 0L),
		missing_count = sum(is.na(grid)),
		resource_species = records$resource_species,
		animal_species = records$animal_species,
		time_step = records$time_step,
		file = records$file
	  )
	})

	simulation_time_steps <- reactive({
	  config_file <- file.path(results_directory, "config", "simulation_params.json")
	  if (!file.exists(config_file)) {
		return(list(error = paste("Simulation configuration not found:", config_file)))
	  }

	  config <- tryCatch(
		jsonlite::fromJSON(config_file, simplifyVector = FALSE),
		error = function(error) error
	  )
	  if (inherits(config, "error")) {
		return(list(error = paste("Unable to read simulation configuration:", conditionMessage(config))))
	  }

	  run_days <- suppressWarnings(as.numeric(config$simulation$runDays))
	  time_steps_per_day <- suppressWarnings(as.numeric(config$simulation$timeStepsPerDay))
	  record_each <- suppressWarnings(as.numeric(config$simulation$outputs$recordEach))
	  if (length(run_days) != 1L || !is.finite(run_days) || run_days < 0 ||
		  length(time_steps_per_day) != 1L || !is.finite(time_steps_per_day) || time_steps_per_day <= 0 ||
		  length(record_each) != 1L || !is.finite(record_each) || record_each < 1 || record_each != floor(record_each)) {
		return(list(error = "The simulation configuration has invalid runDays, timeStepsPerDay or recordEach values."))
	  }

	  list(
		maximum = as.integer(floor(run_days / time_steps_per_day + 0.5)),
		record_each = as.integer(record_each),
		error = NULL
	  )
	})

	time_step <- reactiveVal(0L)

	cell_output_frame <- reactive({
	  config <- simulation_time_steps()
	  if (!is.null(config$error)) return(config)

	  selected_time_step <- as.integer(time_step())
	  is_final_time_step <- config$maximum > 0L && selected_time_step == config$maximum
	  requested_time_step <- if (is_final_time_step) max(0L, selected_time_step - 1L) else selected_time_step
	  output_time_step <- requested_time_step - (requested_time_step %% config$record_each)
	  list(time_step = as.integer(output_time_step), is_final = is_final_time_step, error = NULL)
	})

	observeEvent(simulation_time_steps(), {
	  config <- simulation_time_steps()
	  if (is.null(config$error)) {
		current <- min(max(as.integer(time_step()), 0L), config$maximum)
		time_step(current)
		updateSliderInput(session, "time_step", min = 0, max = config$maximum, value = current, step = config$record_each)
	  }
	}, ignoreInit = FALSE)

	observeEvent(input$time_step, {
	  selected <- suppressWarnings(as.integer(input$time_step))
	  if (length(selected) == 1L && !is.na(selected)) time_step(selected)
	}, ignoreInit = TRUE)

	observeEvent(input$previous_time_step, {
	  config <- simulation_time_steps()
	  if (is.null(config$error)) {
		current <- as.integer(time_step())
		selected <- if (current == config$maximum && current %% config$record_each != 0L) {
		  current - (current %% config$record_each)
		} else {
		  max(0L, current - config$record_each)
		}
		time_step(selected)
		updateSliderInput(session, "time_step", value = selected)
	  }
	})

	observeEvent(input$next_time_step, {
	  config <- simulation_time_steps()
	  if (is.null(config$error)) {
		selected <- min(config$maximum, as.integer(time_step()) + config$record_each)
		time_step(selected)
		updateSliderInput(session, "time_step", value = selected)
	  }
	})

	output$time_step_controls <- renderUI({
	  config <- simulation_time_steps()
	  if (!is.null(config$error)) {
		return(div(class = "alert alert-warning mb-3", role = "alert", config$error))
	  }

	  tagList(
		div(class = "d-flex align-items-end gap-2 mb-3",
		  actionButton(session$ns("previous_time_step"), "Previous", class = "btn-outline-secondary"),
		  actionButton(session$ns("next_time_step"), "Next", class = "btn-outline-secondary"),
		  textOutput(session$ns("time_step_label"), inline = TRUE)
		),
		sliderInput(
		  session$ns("time_step"),
		  "Time step",
		  min = 0,
		  max = config$maximum,
		  value = isolate(time_step()),
		  step = config$record_each,
		  ticks = TRUE,
		  sep = ""
		)
	  )
	})

	output$time_step_label <- renderText({
	  config <- simulation_time_steps()
	  sprintf("Time step %d of %d", time_step(), config$maximum)
	})

	animal_data <- reactive({
	  cell_metadata <- cell_records()
	  simulation_steps <- simulation_time_steps()
	  output_frame <- cell_output_frame()
	  empty_animals <- data.frame(id = character(0), species = character(0), x = numeric(0), y = numeric(0), instar = numeric(0))
	  if (!is.null(cell_metadata$error)) {
		return(list(animals = empty_animals, error = cell_metadata$error, cell_size = NULL))
	  }
	  if (!is.null(simulation_steps$error)) {
		return(list(animals = empty_animals, error = simulation_steps$error, cell_size = NULL))
	  }
	  if (!is.null(output_frame$error)) {
		return(list(animals = empty_animals, error = output_frame$error, cell_size = NULL))
	  }

	  file_time_step <- output_frame$time_step
	  animal_directory <- if (output_frame$is_final) "animals_each_day_end" else "animals_each_day_start"
	  animal_file <- file.path(
		results_directory,
		animal_directory,
		sprintf("animals_day_%010d.txt", file_time_step)
	  )
	  if (!file.exists(animal_file)) {
		return(list(
		  animals = empty_animals,
		  error = paste("Animal records file not found:", animal_file),
		  cell_size = NULL,
		  resource_species = cell_metadata$resource_species,
		  animal_species = cell_metadata$animal_species
		))
	  }

	  records <- tryCatch(
		read.delim(
		  animal_file,
		  header = TRUE,
		  sep = "\t",
		  check.names = FALSE,
		  stringsAsFactors = FALSE,
		  colClasses = "character",
		  quote = "",
		  comment.char = ""
		),
		error = function(error) error
	  )
	  if (inherits(records, "error")) {
		return(list(
		  animals = empty_animals,
		  error = paste("Unable to read animal records file:", conditionMessage(records)),
		  cell_size = NULL,
		  resource_species = cell_metadata$resource_species,
		  animal_species = cell_metadata$animal_species
		))
	  }

	  column_names <- tolower(trimws(names(records)))
	  required_columns <- match(c("id", "species", "x", "y", "poreuse"), column_names)
	  instar_column <- match("instar", column_names)
	  if (anyNA(required_columns)) {
		return(list(
		  animals = empty_animals,
		  error = "The animal records file must contain id, species, X, Y and poreUse columns.",
		  cell_size = NULL,
		  resource_species = cell_metadata$resource_species,
		  animal_species = cell_metadata$animal_species
		))
	  }

	  ids <- trimws(records[[required_columns[[1L]]]])
	  species <- trimws(records[[required_columns[[2L]]]])
	  x <- suppressWarnings(as.numeric(records[[required_columns[[3L]]]]))
	  y <- suppressWarnings(as.numeric(records[[required_columns[[4L]]]]))
	  pore_use <- suppressWarnings(as.numeric(records[[required_columns[[5L]]]]))
	  instar <- if (is.na(instar_column)) rep(NA_real_, nrow(records)) else suppressWarnings(as.numeric(records[[instar_column]]))
	  if (anyNA(ids) || any(!nzchar(ids)) || anyNA(species) || any(!nzchar(species)) || anyDuplicated(ids)) {
		return(list(
		  animals = empty_animals,
		  error = "The animal records file contains missing or duplicate animal IDs/species.",
		  cell_size = NULL,
		  resource_species = cell_metadata$resource_species,
		  animal_species = cell_metadata$animal_species
		))
	  }
	  if (anyNA(x) || anyNA(y) || any(!is.finite(x)) || any(!is.finite(y))) {
		return(list(
		  animals = empty_animals,
		  error = "The animal records file contains invalid continuous X/Y positions.",
		  cell_size = NULL,
		  resource_species = cell_metadata$resource_species,
		  animal_species = cell_metadata$animal_species
		))
	  }
	  if (anyNA(pore_use) || any(!is.finite(pore_use)) || any(pore_use <= 0)) {
		return(list(
		  animals = empty_animals,
		  error = "The animal records file contains invalid poreUse values.",
		  cell_size = NULL,
		  resource_species = cell_metadata$resource_species,
		  animal_species = cell_metadata$animal_species
		))
	  }
	  if (is.na(instar_column) || anyNA(instar) || any(!is.finite(instar)) || any(instar < 1) || any(instar != floor(instar))) {
		return(list(
		  animals = empty_animals,
		  error = "The animal records must contain a valid instar column to display habitat domains.",
		  cell_size = NULL,
		  resource_species = cell_metadata$resource_species,
		  animal_species = cell_metadata$animal_species
		))
	  }

	  animals <- data.frame(id = ids, species = species, x = x, y = y, pore_use = pore_use, instar = instar, stringsAsFactors = FALSE)
	  config_file <- file.path(results_directory, "config", "landscape_map_params.json")
	  if (!file.exists(config_file)) {
		return(list(
		  animals = animals,
		  error = paste("Map scale configuration not found:", config_file),
		  cell_size = NULL,
		  resource_species = cell_metadata$resource_species,
		  animal_species = cell_metadata$animal_species
		))
	  }

	  landscape_config <- tryCatch(
		jsonlite::fromJSON(config_file, simplifyVector = FALSE),
		error = function(error) error
	  )
	  if (inherits(landscape_config, "error")) {
		return(list(
		  animals = animals,
		  error = paste("Unable to read map scale configuration:", conditionMessage(landscape_config)),
		  cell_size = NULL,
		  resource_species = cell_metadata$resource_species,
		  animal_species = cell_metadata$animal_species
		))
	  }

	  cell_size <- suppressWarnings(as.numeric(landscape_config$landscape$mapConfig$landscapeWideParams$minCellSize))
	  if (length(cell_size) != 1L || is.na(cell_size) || !is.finite(cell_size) || cell_size <= 0) {
		return(list(
		  animals = animals,
		  error = "The map scale configuration does not contain a valid minCellSize.",
		  cell_size = NULL,
		  resource_species = cell_metadata$resource_species,
		  animal_species = cell_metadata$animal_species
		))
	  }

	  list(
		animals = animals,
		error = NULL,
		cell_size = cell_size,
		resource_species = cell_metadata$resource_species,
		animal_species = cell_metadata$animal_species,
		file = animal_file,
		time_step = as.integer(time_step())
	  )
	})

	domain_records <- reactive({
	  domain_file <- file.path(results_directory, "habitat_domain_cells.txt")
	  if (!file.exists(domain_file)) {
		return(list(error = paste(
		  "Habitat domain data is not available in this simulation output.",
		  "Rerun the simulation with this Weaver version and saveCellsEachDay enabled.",
		  "Expected file:", domain_file
		)))
	  }

	  records <- tryCatch(
		read.delim(
		  domain_file,
		  header = TRUE,
		  sep = "\t",
		  check.names = FALSE,
		  stringsAsFactors = FALSE,
		  colClasses = "character",
		  quote = "",
		  comment.char = ""
		),
		error = function(error) error
	  )
	  if (inherits(records, "error")) {
		return(list(error = paste("Unable to read habitat domain data:", conditionMessage(records))))
	  }

	  column_names <- tolower(trimws(names(records)))
	  required_columns <- match(c("x", "y", "species", "instar"), column_names)
	  if (anyNA(required_columns)) {
		return(list(error = "The habitat domain file must contain X, Y, species and instar columns."))
	  }

	  x <- suppressWarnings(as.numeric(records[[required_columns[[1L]]]]))
	  y <- suppressWarnings(as.numeric(records[[required_columns[[2L]]]]))
	  species <- trimws(records[[required_columns[[3L]]]])
	  instar <- suppressWarnings(as.numeric(records[[required_columns[[4L]]]]))
	  if (anyNA(x) || anyNA(y) || any(!is.finite(x)) || any(!is.finite(y)) || any(x != floor(x)) || any(y != floor(y)) ||
		  anyNA(species) || any(!nzchar(species)) || anyNA(instar) || any(!is.finite(instar)) || any(instar < 1) || any(instar != floor(instar))) {
		return(list(error = "The habitat domain file contains invalid coordinates, species or instar values."))
	  }

	  domain <- data.frame(x = as.integer(x), y = as.integer(y), species = species, instar = as.integer(instar), stringsAsFactors = FALSE)
	  if (anyDuplicated(domain)) {
		return(list(error = "The habitat domain file contains duplicate cell/species/instar records."))
	  }
	  list(error = NULL, records = domain, file = domain_file)
	})

	selected_animal_ids <- reactiveVal(character(0))
	pinned_animal_id <- reactiveVal("")
	animals_initialized <- reactiveVal(FALSE)
	selected_domain_animal_id <- reactiveVal("")

	observeEvent(animal_data(), {
	  data <- animal_data()
	  if (!is.null(data$error) || nrow(data$animals) == 0L) return()

	  available_ids <- data$animals$id
	  selected_id <- isolate(selected_domain_animal_id())
	  if (!selected_id %in% available_ids) selected_id <- available_ids[[1L]]
	  selected_domain_animal_id(selected_id)
	  choices <- stats::setNames(available_ids, paste(data$animals$species, available_ids, sep = " — "))
	  updateSelectInput(session, "selected_domain_animal", choices = choices, selected = selected_id)
	}, ignoreInit = FALSE)

	observeEvent(input$selected_domain_animal, {
	  selected <- input$selected_domain_animal
	  if (is.null(selected)) selected <- ""
	  selected_domain_animal_id(selected)
	}, ignoreInit = TRUE)

	species_colors <- reactive({
	  species <- cell_records()$animal_species
	  colors <- grDevices::hcl.colors(max(length(species), 1L), palette = "Dark 3")	
	  stats::setNames(colors[seq_along(species)], species)
	})

	habitat_domain_data <- reactive({
	  domains <- domain_records()
	  if (!is.null(domains$error)) return(list(error = domains$error))
	  animals <- animal_data()
	  if (!is.null(animals$error)) return(list(error = animals$error))

	  selected_animal <- animals$animals[animals$animals$id == selected_domain_animal_id(), , drop = FALSE]
	  if (nrow(selected_animal) != 1L) {
		return(list(error = "The selected animal is not present at this time step."))
	  }

	  animal_domain <- domains$records[
		domains$records$species == selected_animal$species[[1L]] & domains$records$instar == selected_animal$instar[[1L]],
		c("x", "y"), drop = FALSE
	  ]
	  list(
		error = NULL,
		coordinates = animal_domain,
		count = nrow(animal_domain),
		species = selected_animal$species[[1L]],
		instar = selected_animal$instar[[1L]],
		id = selected_animal$id[[1L]]
	  )
	})

	observeEvent(animal_data(), {
	  data <- animal_data()
	  animals <- data$animals
	  old_selection <- isolate(selected_animal_ids())
	  if (!isTRUE(isolate(animals_initialized()))) {
		selected_animal_ids(animals$id)
		animals_initialized(TRUE)
	  } else {
		selected_animal_ids(intersect(old_selection, animals$id))
	  }
	  if (!pinned_animal_id() %in% selected_animal_ids()) pinned_animal_id("")
	  updateSelectizeInput(session, "selected_animals", choices = stats::setNames(animals$id, paste(animals$species, animals$id, sep = " — ")), selected = animals$id, server = FALSE)
	  updateSelectizeInput(session, "selected_animals", selected = selected_animal_ids(), server = FALSE)
	  updateSelectInput(session, "pinned_animal", choices = c("None" = "", stats::setNames(animals$id, paste(animals$species, animals$id, sep = " — "))), selected = pinned_animal_id())
	}, ignoreInit = FALSE)

	observeEvent(input$toggle_all_animals, {
	  animals <- animal_data()$animals
	  if (length(selected_animal_ids()) == nrow(animals)) {
		selected_animal_ids(character(0))
		updateSelectizeInput(session, "selected_animals", selected = character(0), server = FALSE)
	  } else {
		selected_animal_ids(animals$id)
		updateSelectizeInput(session, "selected_animals", selected = animals$id, server = FALSE)
	  }
	})

	observeEvent(input$selected_animals, {
	  selected <- input$selected_animals
	  if (is.null(selected)) selected <- character(0)
	  selected_animal_ids(selected)
	  if (!length(selected) || !pinned_animal_id() %in% selected) {
		pinned_animal_id("")
		updateSelectInput(session, "pinned_animal", selected = "")
	  }
	}, ignoreInit = TRUE)

	observeEvent(input$pinned_animal, {
	  pinned <- input$pinned_animal
	  if (is.null(pinned)) pinned <- ""
	  pinned_animal_id(pinned)
	}, ignoreInit = TRUE)

	output$animal_controls <- renderUI({
	  data <- animal_data()
	  animals <- data$animals
	  if (nrow(animals) == 0L) {
		return(div(class = "text-muted mb-3", "No animal records are available for day 0."))
	  }

	  choices <- stats::setNames(animals$id, paste(animals$species, animals$id, sep = " — "))
	  tagList(
		div(class = "d-flex flex-wrap align-items-end gap-3 mb-3",
		  div(style = "min-width: 280px; flex: 1;",
			selectizeInput(session$ns("selected_animals"), "Visible animals", choices = choices, selected = isolate(selected_animal_ids()), multiple = TRUE, options = list(plugins = list("remove_button")))
		  ),
		div(class = "d-flex align-items-end gap-2",
			actionButton(session$ns("toggle_all_animals"), "Select/deselect all", class = "btn-outline-secondary"),
			selectInput(session$ns("pinned_animal"), "Pinned animal", choices = c("None" = "", choices), selected = pinned_animal_id(), selectize = FALSE)
		  )
		)
	  )
	})

	output$habitat_domain_controls <- renderUI({
	  data <- animal_data()
	  if (!is.null(data$error)) {
		return(div(class = "alert alert-warning mb-3", role = "alert", data$error))
	  }
	  if (nrow(data$animals) == 0L) {
		return(div(class = "text-muted mb-3", "No animals are available at this time step."))
	  }

	  choices <- stats::setNames(data$animals$id, paste(data$animals$species, data$animals$id, sep = " — "))
	  selected <- isolate(selected_domain_animal_id())
	  if (!selected %in% data$animals$id) selected <- data$animals$id[[1L]]
	  selectInput(session$ns("selected_domain_animal"), "Animal used for habitat domain", choices = choices, selected = selected, selectize = TRUE)
	})

	output$animal_summary <- renderUI({
	  data <- animal_data()
	  if (!is.null(data$error)) {
		return(div(class = "alert alert-warning mb-2", role = "alert", data$error))
	  }
	  if (length(data$animals$id) == 0L) {
		return(div(class = "text-muted mb-2", "No animals were recorded for day 0."))
	  }
	  species <- cell_records()$animal_species
	  species <- species[species %in% data$animals$species]
	  domain <- habitat_domain_data()
	  domain_summary <- if (!is.null(domain$error)) {
		div(class = "alert alert-warning mb-2", role = "alert", domain$error)
	  } else {
		div(class = "d-flex flex-wrap gap-3 mb-2 text-muted",
		  span(sprintf("Domain: %s — instar %d", domain$species, domain$instar)),
		  span(sprintf("Domain cells: %s", format(domain$count, big.mark = ",")))
		)
	  }
	  tagList(
	  div(class = "d-flex flex-wrap gap-3 mb-2 text-muted",
		span(sprintf("Animals: %d", nrow(data$animals))),
		span(sprintf("Species: %s", paste(species, collapse = ", "))),
		if (nzchar(pinned_animal_id())) span("Pinned animal: ★")
	  ),
	  domain_summary
	  )
	})

	output$movement_grid <- plotly::renderPlotly({
	  data <- grid_data()
	  if (!is.null(data$error)) {
		shiny::validate(shiny::need(FALSE, data$error))
	  }

	  legend_items <- list(
		list(name = "Obstacle", color = "#D9F0E3", code = 0L, show_legend = TRUE),
		list(name = "Free cell", color = "#263238", code = 1L, show_legend = FALSE),
		list(name = "Missing cell record", color = "#B0BEC5", code = NA_integer_, show_legend = FALSE)
	  )
	  legend_items <- c(legend_items, lapply(data$resource_combinations, function(combination) {
		list(
		  name = combination,
		  color = unname(data$combination_colors[[combination]]),
		  code = match(combination, data$resource_combinations) + 1L,
		  show_legend = TRUE
		)
	  }))
	  plot <- plotly::plot_ly()
	  for (item in legend_items) {
		category_cells <- if (is.na(item$code)) {
		  is.na(data$grid)
		} else {
		  !is.na(data$grid) & data$grid == item$code
		}
		category_grid <- matrix(NA_real_, nrow = nrow(data$grid), ncol = ncol(data$grid))
		category_grid[category_cells] <- 1
		category_hover <- matrix(NA_character_, nrow = nrow(data$grid), ncol = ncol(data$grid))
		if (is.na(item$code)) {
		  category_hover[category_cells] <- "Missing cell record"
		} else {
		  category_hover[category_cells] <- data$hover_labels[category_cells]
		}
		plot <- plot |>
		  plotly::add_trace(
			type = "heatmap",
			x = data$x,
			y = data$y,
			z = category_grid,
			text = category_hover,
			colorscale = list(list(0, item$color), list(1, item$color)),
			zmin = 0,
			zmax = 1,
			name = item$name,
			legendgroup = item$name,
			inherit = FALSE,
			showscale = FALSE,
			showlegend = FALSE,
			hoverongaps = FALSE,
			hovertemplate = "X: %{x}<br>Y: %{y}<br>%{text}<extra></extra>",
			xgap = 1,
			ygap = 1
		  )
		if (item$show_legend) {
		  plot <- plot |>
			plotly::add_trace(
			  type = "scatter",
			  mode = "markers",
			  x = max(data$x) + 1,
			  y = max(data$y) + 1,
			  inherit = FALSE,
			  xaxis = "x",
			  yaxis = "y",
			  name = item$name,
			  legendgroup = item$name,
			  marker = list(symbol = "square", color = item$color, size = 10, line = list(color = "#59636A", width = 0.5)),
			  cliponaxis = TRUE,
			  hoverinfo = "skip",
			  showlegend = TRUE
			)
		}
	  }
	  domain_legend_name <- "Habitat domain (hatched) for selected animal's instar"
	  plot <- plot |>
		plotly::add_trace(
			type = "scatter",
			mode = "lines",
			x = c(max(data$x) + 1, max(data$x) + 2),
			y = c(max(data$y) + 1, max(data$y) + 2),
			inherit = FALSE,
			xaxis = "x",
			yaxis = "y",
			name = domain_legend_name,
			legendgroup = domain_legend_name,
			line = list(color = "#FFD700", width = 3),
			cliponaxis = TRUE,
			hoverinfo = "skip",
			showlegend = TRUE
		)
	  domain <- habitat_domain_data()
	  if (is.null(domain$error) && domain$count > 0L) {
		in_grid <- domain$coordinates$x >= min(data$x) & domain$coordinates$x <= max(data$x) &
		  domain$coordinates$y >= min(data$y) & domain$coordinates$y <= max(data$y)
		domain_coordinates <- domain$coordinates[in_grid, , drop = FALSE]
		if (nrow(domain_coordinates) > 0L) {
			stripe_offsets <- c(-0.6, -0.2, 0.2, 0.6)
			stripe_half_width <- 0.48
			stripe_segments <- lapply(stripe_offsets, function(offset) {
			  local_x_start <- pmax(-stripe_half_width, -stripe_half_width - offset)
			  local_x_end <- pmin(stripe_half_width, stripe_half_width - offset)
			  list(
				x_start = domain_coordinates$x + local_x_start,
				y_start = domain_coordinates$y + local_x_start + offset,
				x_end = domain_coordinates$x + local_x_end,
				y_end = domain_coordinates$y + local_x_end + offset
			  )
			})
			hatch_x <- unlist(lapply(stripe_segments, function(segments) {
			  as.vector(rbind(segments$x_start, segments$x_end, rep(NA_real_, length(segments$x_start))))
			}), use.names = FALSE)
			hatch_y <- unlist(lapply(stripe_segments, function(segments) {
			  as.vector(rbind(segments$y_start, segments$y_end, rep(NA_real_, length(segments$y_start))))
			}), use.names = FALSE)
			plot <- plot |>
			  plotly::add_trace(
				type = "scatter",
				mode = "lines",
				x = hatch_x,
				y = hatch_y,
				inherit = FALSE,
				xaxis = "x",
				yaxis = "y",
				name = domain_legend_name,
				legendgroup = domain_legend_name,
				line = list(color = "#FFD700", width = 3),
				hoverinfo = "skip",
				showlegend = FALSE,
				connectgaps = FALSE
			  )
		}
	  }
	  animals <- animal_data()
	  if (is.null(animals$error) && nrow(animals$animals) > 0L) {
		visible_ids <- selected_animal_ids()
		visible_ids <- union(visible_ids, selected_domain_animal_id())
		visible_animals <- animals$animals[animals$animals$id %in% visible_ids, , drop = FALSE]
		visible_animals$x <- visible_animals$x / animals$cell_size - 0.5
		visible_animals$y <- visible_animals$y / animals$cell_size - 0.5
		visible_animals <- visible_animals[
			visible_animals$x >= min(data$x) - 0.5 & visible_animals$x <= max(data$x) + 0.5 &
			visible_animals$y >= min(data$y) - 0.5 & visible_animals$y <= max(data$y) + 0.5,
			, drop = FALSE
		]
		if (nrow(visible_animals) > 0L) {
			species <- cell_records()$animal_species
			species <- species[species %in% visible_animals$species]
			color_map <- species_colors()
			for (index in seq_along(species)) {
				species_animals <- visible_animals[visible_animals$species == species[[index]], , drop = FALSE]
				circle_angles <- seq(0, 2 * pi, length.out = 33L)
				circle_data <- lapply(seq_len(nrow(species_animals)), function(animal_index) {
				  animal <- species_animals[animal_index, , drop = FALSE]
				  radius <- animal$pore_use / animals$cell_size / 2
				  hover_label <- sprintf("Species: %s<br>ID: %s<br>poreUse: %s", animal$species, animal$id, animal$pore_use)
				  list(
					x = c(animal$x + radius * cos(circle_angles), NA_real_),
					y = c(animal$y + radius * sin(circle_angles), NA_real_),
					text = c(rep(hover_label, length(circle_angles)), NA_character_)
				  )
				})
				circle_x <- unlist(lapply(circle_data, `[[`, "x"), use.names = FALSE)
				circle_y <- unlist(lapply(circle_data, `[[`, "y"), use.names = FALSE)
				circle_text <- unlist(lapply(circle_data, `[[`, "text"), use.names = FALSE)
				plot <- plot |>
					plotly::add_trace(
						type = "scatter",
						mode = "lines",
						x = circle_x,
						y = circle_y,
						inherit = FALSE,
						xaxis = "x",
						yaxis = "y",
						name = species[[index]],
						legendgroup = species[[index]],
						line = list(color = unname(color_map[[species[[index]]]]), width = 1.5),
						text = circle_text,
						hovertemplate = "%{text}<extra></extra>",
						connectgaps = FALSE
					)
			}
		}
		pinned <- animals$animals[animals$animals$id == pinned_animal_id() & animals$animals$id %in% selected_animal_ids(), , drop = FALSE]
		if (nrow(pinned) == 1L) {
			pinned_x <- pinned$x / animals$cell_size - 0.5
			pinned_y <- pinned$y / animals$cell_size - 0.5
			if (pinned_x >= min(data$x) - 0.5 && pinned_x <= max(data$x) + 0.5 && pinned_y >= min(data$y) - 0.5 && pinned_y <= max(data$y) + 0.5) {
				plot <- plot |>
					plotly::add_trace(
						type = "scatter",
						mode = "markers",
						x = pinned_x,
						y = pinned_y,
						inherit = FALSE,
						xaxis = "x",
						yaxis = "y",
						name = paste("Pinned:", pinned$id),
						marker = list(symbol = "star", color = "#FFD700", size = 18, line = list(color = "#5D4037", width = 1)),
						text = paste("Pinned animal —", pinned$species, "ID:", pinned$id),
						hovertemplate = "%{text}<extra></extra>",
						showlegend = FALSE
					)
			}
		}
	  }
	  plot_title <- sprintf("World cell grid — time step %d", time_step())
	  domain <- habitat_domain_data()
	  if (is.null(domain$error)) {
		plot_title <- sprintf("Habitat domain — %s, instar %d — time step %d", domain$species, domain$instar, time_step())
	  }
	  plot |>
		plotly::layout(
		  title = list(text = plot_title, x = 0.5),
		  showlegend = TRUE,
		  legend = list(font = list(size = 10), groupclick = "togglegroup"),
		  xaxis = list(title = "X (cell)", range = c(min(data$x) - 0.5, max(data$x) + 0.5), constrain = "domain"),
		  yaxis = list(title = "Y (cell)", range = c(min(data$y) - 0.5, max(data$y) + 0.5), scaleanchor = "x", scaleratio = 1, constrain = "domain"),
		  margin = list(l = 60, r = 20, t = 55, b = 50),
		  paper_bgcolor = "#FFFFFF",
		  plot_bgcolor = "#FFFFFF",
		  dragmode = "zoom"
		) |>
		plotly::config(displayModeBar = TRUE, displaylogo = FALSE, scrollZoom = TRUE)
	})

	output$movement_grid_summary <- renderUI({
	  data <- grid_data()
	  if (!is.null(data$error)) {
		return(div(class = "alert alert-warning mb-0", role = "alert", data$error))
	  }

	  div(class = "d-flex flex-wrap gap-3 mt-2 text-muted",
		span(sprintf("Grid: %d × %d cells", data$width, data$height)),
		span(sprintf("Obstacles: %s", format(data$obstacle_count, big.mark = ","))),
		span(sprintf("Free cells: %s", format(data$free_count, big.mark = ","))),
		if (data$missing_count > 0L) span(sprintf("Unrecorded cells: %s", format(data$missing_count, big.mark = ",")))
	  )
	})

	grid_data
  })
}
