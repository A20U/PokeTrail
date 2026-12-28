"""在当前目录运行。可将输出 MP4 或 GIF 路径作为第一个参数传入。"""
from pathlib import Path
import subprocess
import sys
import shutil
import os
os.chdir(Path(__file__).resolve().parent)
ffmpeg = shutil.which('ffmpeg')
if not ffmpeg:
    import imageio_ffmpeg
    ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()
target = Path(sys.argv[1]) if len(sys.argv)>1 else Path('../checks/PokeTrail.mp4')
as_loop = target.suffix.lower() == '.gif'
if as_loop:
    solo = len(sys.argv)>2 and sys.argv[2] == 'tumble'
    render, size, rate = ('tumble', '672x372', '50') if solo else ('loop', '932x524', '50')
    if len(sys.argv)>2 and sys.argv[2]=='feature':
        render, size, rate = 'featuregif', '960x540', '50'
    if len(sys.argv)>2 and sys.argv[2]=='focus':
        render, size, rate = 'focus', '848x420', '50'
    # Keep the six small cursor dots and the fine yellow strokes out of
    # the palette quantizer. Leave the last cell free for transparency.
    accents = ('ffcb20', '42bded', '32cf9f', 'ff832d', 'fa90c0', 'ff5740')
    if render=='focus':
        accents+=('ffff16', 'fff618', 'f9ea17', 'e9d31e')
    base=15-len(accents)
    pins = ','.join(f'drawbox=x={i+base}:y=15:w=1:h=1:color=0x{c}:t=fill:replace=1' for i,c in enumerate(accents))
    palette = (f'split[main][p];[p]palettegen=stats_mode=full:max_colors={256-len(accents)},format=rgba,'
               + pins + '[p1];[main][p1]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle')
    args = ['-filter_complex', palette,
            '-loop', '0', '-gifflags', '+transdiff+offsetting']
else:
    render, size, rate = 'film', '1600x900', '60'
    if len(sys.argv)>2 and sys.argv[2]=='feature':
        render = 'feature'
    args = ['-vf', 'scale=in_range=full:out_range=limited:out_color_matrix=bt709,format=yuv420p',
            '-c:v', 'libx264', '-preset', 'medium', '-threads', '4', '-crf', '14',
            '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709',
            '-metadata', 'title=PokéTrail 2.0 · 宝可梦 3D 指针', '-movflags', '+faststart']
with subprocess.Popen(['../bin/test.exe',render], stdout=subprocess.PIPE) as frames:
    enc = subprocess.run([ffmpeg, '-hide_banner', '-loglevel', 'error', '-y', '-f', 'rawvideo',
        '-pixel_format', 'bgra', '-video_size', size, '-framerate', rate, '-i', 'pipe:0', '-an',
        *args, str(target)],stdin=frames.stdout)
    frames.stdout.close()
    if enc.returncode or frames.wait():
        raise RuntimeError('视频编码失败')
print(target.name,target.stat().st_size,'bytes')
subprocess.run([ffmpeg, '-hide_banner','-nostdin','-loglevel','error','-i',str(target),'-f','null','-'],check=True)
