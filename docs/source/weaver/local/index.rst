
======================
Weaver — Documentation
======================

Welcome to the official documentation for **Weaver**.

Find a clear starting point whether you are installing Weaver, learning how to use it,
or contributing to the project. New users can begin with the installation guide; the
sections below group the rest of the documentation by topic.

Explore the documentation
=========================

.. grid:: 1 1 2 2
   :gutter: 3

   .. grid-item-card:: User guide
      :class-card: weaver-doc-card

      .. raw:: html

         <i class="fa-solid fa-book-open weaver-card-icon" aria-hidden="true"></i>

      Install, configure, and use Weaver in your own projects.

      * :doc:`Installation <user_guide/installation>`
      * :doc:`Configuration <user_guide/configuration>`
      * :doc:`Usage <user_guide/usage>` and :doc:`examples <user_guide/examples>`
      * :doc:`Troubleshooting <user_guide/troubleshooting>`

   .. grid-item-card:: Developer guide
      :class-card: weaver-doc-card

      .. raw:: html

         <i class="fa-solid fa-code weaver-card-icon" aria-hidden="true"></i>

      Learn about the project internals, development workflow, and contribution standards.

      * :doc:`Build system <developer_guide/build_system>`
      * .. dropdown:: Project features

           * :doc:`Animal navigation <developer_guide/animal_navigation>`
           * :doc:`Parallelization <developer_guide/parallelization>`
           * :doc:`Serialization <developer_guide/serialization>`
      * :doc:`Adding features <developer_guide/adding_features>` and :doc:`code style <developer_guide/code_style>`
      * :doc:`Contribution guide <developer_guide/contribution>`
      * :doc:`JSON validator <developer_guide/json_validator>`

   .. grid-item-card:: API reference
      :class-card: weaver-doc-card

      .. raw:: html

         <i class="fa-solid fa-diagram-project weaver-card-icon" aria-hidden="true"></i>

      Browse the generated reference for Weaver's public API.

      * :doc:`API reference <reference/api>`

   .. grid-item-card:: Testing and deployment
      :class-card: weaver-doc-card

      .. raw:: html

         <i class="fa-solid fa-vial weaver-card-icon" aria-hidden="true"></i>

      Find guidance on validating changes and understanding the delivery pipeline.

      * :doc:`Testing overview <testing/overview>`
      * :doc:`Unit tests <testing/unit_tests>` and :doc:`serialization tests <testing/serialization_tests>`
      * :doc:`CI/CD <testing/ci_cd>`

Additional resources
====================

.. grid:: 1 1 2 2
   :gutter: 3

   .. grid-item-card:: Project repository
      :class-card: weaver-doc-card

      .. raw:: html

         <i class="fa-solid fa-code-branch weaver-card-icon" aria-hidden="true"></i>

      Browse the source code, releases, and project history in the `Project Repository`_.

   .. grid-item-card:: Report an issue
      :class-card: weaver-doc-card

      .. raw:: html

         <i class="fa-solid fa-comment-dots weaver-card-icon" aria-hidden="true"></i>

      Found a problem or have an idea? Share it through `Report Issues`_.

.. toctree::
   :hidden:
   :maxdepth: 2
   :caption: User Guide

   user_guide/installation
   user_guide/configuration
   user_guide/usage
   user_guide/examples
   user_guide/troubleshooting

.. toctree::
   :hidden:
   :maxdepth: 2
   :caption: Developer Guide

   developer_guide/build_system
   developer_guide/adding_features
   developer_guide/animal_navigation
   developer_guide/parallelization
   developer_guide/serialization
   developer_guide/contribution
   developer_guide/code_style
   developer_guide/json_validator

.. toctree::
   :hidden:
   :maxdepth: 1
   :caption: Reference

   reference/api

.. toctree::
   :hidden:
   :maxdepth: 2
   :caption: Testing and Deployment

   testing/overview
   testing/unit_tests
   testing/serialization_tests
   testing/ci_cd
