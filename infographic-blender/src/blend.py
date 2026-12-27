# Запускает Blender без окна и передаёт ему все аргументы. Путь к программе: переменная BLENDER или стандартная папка установки.
import glob, os, subprocess, sys
B = os.environ.get('BLENDER') or next(iter(sorted(glob.glob(r'C:\Program Files\Blender Foundation\Blender *\blender.exe'), reverse=True)), 'blender')
sys.exit(subprocess.run([B, '-b', '--factory-startup', '--python-exit-code', '1', *sys.argv[1:]]).returncode)
