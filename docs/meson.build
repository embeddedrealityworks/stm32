asciidoc = find_program('asciidoctor', required: false)

alldocs = []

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

# API reference of the hand-written headers: meson compile reference.
mrdocs = find_program('mrdocs', required: false)
if mrdocs.found()
    # Never built: it is here so that its command lands in compile_commands.json.
    static_library('reference-tu', 'reference.cpp', dependencies: stm32_dep, build_by_default: false)
    run_target(
        'reference',
        command: [
            find_program('../scripts/mrdocs.py'),
            meson.project_build_root(),
            meson.current_build_dir() / 'reference',
        ],
    )
endif
