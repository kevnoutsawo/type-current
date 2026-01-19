type_current_sources = [
  'main.c',
  'tc-app.c',
  'tc-window.c',
  'tc-font-object.c',
  'tc-font-manager.c',
  'tc-font-card.c',
  'tc-inspector.c',
  'tc-google-fonts.c',
]

type_current_deps = [
  dependency('gtk4'),
  dependency('libadwaita-1'),
  dependency('pango'),
  dependency('pangocairo'),
  dependency('pangoft2'),
  dependency('freetype2'),
  dependency('fontconfig'),
  dependency('libcurl'),
  dependency('json-glib-1.0'),
]

executable('type-current', type_current_sources,
  dependencies: type_current_deps,
  install: true,
)
