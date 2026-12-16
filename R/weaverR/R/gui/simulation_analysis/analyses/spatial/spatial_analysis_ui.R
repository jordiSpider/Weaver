mod_movement_analysis_ui <- function(id) {
	mod_spatial_analysis_ui(id)
}

mod_spatial_analysis_ui <- function(id) {
	ns <- NS(id)
  bslib::card(
	bslib::card_header("Movement analysis"),
	bslib::card_body(
	  div(class = "row g-3 align-items-start",
		div(class = "col-12 col-lg-3",
		  uiOutput(ns("time_step_controls")),
		  uiOutput(ns("animal_controls")),
		  uiOutput(ns("habitat_domain_controls")),
		  uiOutput(ns("animal_summary"))
		),
		div(class = "col-12 col-lg-9",
		  plotly::plotlyOutput(ns("movement_grid"), height = "650px"),
		  uiOutput(ns("movement_grid_summary"))
		)
	  )
	)
  )
}
