desktop_file = i18n.merge_file(
  input: 'com.example.TypeCurrent.desktop.in',
  output: 'com.example.TypeCurrent.desktop',
  type: 'desktop',
  po_dir: '../po',
  install: true,
  install_dir: join_paths(get_option('prefix'), get_option('datadir'), 'applications')
)

validate = find_program('desktop-file-validate', required: false)
if validate.found()
  test('Validate desktop file', validate,
    args: [desktop_file]
  )
endif
