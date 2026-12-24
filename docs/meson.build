asciidoc = find_program('asciidoctor', required: false)

alldocs = []
# The manual links to the reference when there is one.
api_args = []

# API reference from the headers' comments: ninja docs/reference.
# 1.18: the page layout and C++20 concept fixes need a recent one.
doxygen = find_program('doxygen', version: '>=1.18', required: false)
if doxygen.found()
    doxyfile = configure_file(
        input: 'doxygen/Doxyfile.in',
        output: 'Doxyfile',
        configuration: {
            'PROJECT_NAME': meson.project_name(),
            'PROJECT_VERSION': meson.project_version(),
            'SOURCE_ROOT': meson.project_source_root(),
            'DOXYGEN_DIR': meson.current_source_dir() / 'doxygen',
            'BUILD_ROOT': meson.project_build_root(),
            'OUTPUT_DIR': meson.current_build_dir(),
        },
    )

    api_target = custom_target(
        'reference',
        command: [doxygen, '@INPUT@'],
        input: doxyfile,
        output: 'reference',
        # It finds the headers itself, so ninja cannot tell when they change.
        build_always_stale: true,
    )
    alldocs += api_target
    api_args = ['-a', 'api=../reference']
else
    message('doxygen 1.18 or newer not found, skipping api documentation build')
endif

if asciidoc.found()
    adoc_files = files('index.adoc')

    alldocs += custom_target(
        'adocs',
        command: [
            asciidoc,
            '-b',
            'html5',
            '-d',
            'book',
            '--failure-level',
            'ERROR',
            '-r',
            'asciidoctor-diagram',
            '-a',
            'release-version=@0@'.format(meson.project_version()),
            api_args,
            '@INPUT@',
            '-D',
            '@OUTPUT@',
        ],
        input: adoc_files,
        output: 'manual',
        build_always_stale: true,
    )
else
    message('asciidoctor not found, skipping documentation build')
endif

run_target('docs', command: ['echo', 'Built docs'], depends: alldocs)
