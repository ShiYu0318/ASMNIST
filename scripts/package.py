"""Build release archives from known program assets. Excludes private runs, speaker notes and Irvine32.lib."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
VERSION = 'v1.1.0'
common = ['README.md', 'README.zh-TW.md', 'LICENSE', 'THIRD_PARTY.md', 'Makefile', 'build.bat', '.gitignore',
          '.gitattributes', 'assets/logo/asmnist.svg', 'models/paths.csv',
          'models/checks.txt', 'models/port.txt', 'models/reference.csv',
          'models/study.bin', 'models/study.frames', 'models/study.csv', 'models/study.trace',
          'models/ctc.bin', 'models/ctc.csv']
for folder, extensions in [('src', '.asm .c .h .inc'), ('tests', '.h .inc .c .py'),
                           ('scripts', '.py .sh'), ('experiments', '.csv .txt'),
                           ('docs/figures', '.png')]:
    for path in sorted((root / folder).rglob('*')):
        if path.suffix in extensions.split() and not path.name.startswith('.'):
            common.append(path.relative_to(root).as_posix())
common += ['docs/' + name for name in ('Analysis.md', 'Sequence.md', 'Demo.html', 'Guide.md',
                                      'latex/report.pdf', 'latex/slides.pdf')]
common.extend(p.relative_to(root).as_posix() for p in sorted((root/'docs/latex').glob('*.tex'))
              if p.name not in {'script.tex', 'course-info.tex'})
runtime = ['ASMNIST.exe', 'data/train-images', 'data/train-labels',
           'data/t10k-images', 'data/t10k-labels']

def release(name, files):
    archive = root / 'dist' / ('ASMNIST-' + VERSION + '-' + name + '.zip')
    archive.parent.mkdir(exist_ok=True)
    tmp = archive.with_suffix('.tmp')
    with ZipFile(tmp, 'w', ZIP_DEFLATED) as package:
        for item in files:
            package.write(root / item, item)
    with ZipFile(tmp) as package:
        bad = package.testzip()
        if bad:
            raise RuntimeError(bad)
        print(name, len(package.namelist()), 'files verified')
    tmp.replace(archive)

if __name__ == '__main__':
    release('Source', common)
    release('Windows-x86', common + runtime)
