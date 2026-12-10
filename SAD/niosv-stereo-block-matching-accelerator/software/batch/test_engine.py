"""Exercise the C engine against the independent test backend without a live USB peer."""
import io
import os
from pathlib import Path
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
tests = here.parents[1]/'tests/batch'
sys.dont_write_bytecode = True
sys.path.insert(0, str(tests))
import wire as w


def run(exe, inp, **extra):
    proc = subprocess.run([exe], input=inp, capture_output=True, check=True, timeout=60,
                          env={**os.environ, **extra})
    return io.BytesIO(proc.stdout), proc.stderr.decode()


def test(exe, count):
    begin = w.packet(w.BEGIN,count)
    pairs = [w.planes(i) for i in range(count)]
    preload = begin+b''.join(w.packet(w.PAIR,i,a+b) for i,(a,b) in enumerate(pairs))
    go = w.packet(w.RUN,count)
    stream, trace = run(exe, preload+go+b''.join(w.packet(w.ACK,i) for i in range(count)))
    for i in [count,*range(count)]: assert w.receive(stream)==(w.OK,w.SESSION,i,b'')
    for i,(a,b) in enumerate(pairs):
        kind,sid,idx,p = w.receive(stream)
        assert (kind,sid,idx)==(w.MAP,w.SESSION,i)
        start,done,hz,frame = w.struct.unpack('<4I',p[:16])
        assert (done-start)&0xffffffff==17 and hz==50000000 and frame==i
        assert p[16:]==w.oracle(a,b)
    assert w.receive(stream)==(w.OK,w.SESSION,count-1,b'') and not stream.read()
    assert f'starts {count} overlaps {count-1}' in trace
    print(f'PASS {count} maps: every byte, CRC, telemetry, ACK and {count-1} overlaps')
    if count!=3: return
    for data,env,code,starts in [
        (begin[:-1],{},5,0), (begin+w.packet(w.RUN,count),{},3,0),
        (preload+go,{'EMU_STUCK':'1'},9,1),
        (preload+go+w.packet(w.ACK,1),{},3,2),
        (preload+go+w.packet(w.BEGIN,1,session=1),{},3,2),
        (begin+w.packet(w.ACK,0,session=1),{},2,0),
        (begin+w.packet(w.PAIR,0,b'bad'),{},1,0),
        (begin+w.packet(w.PAIR,0,b''.join(pairs[0]))[:-4]+bytes(4),{},4,0)]:
        stream,trace=run(exe,data,**env)
        assert f'latched {code} starts {starts} ' in trace, trace
        if code!=5:
            msgs=[]
            while stream.tell()<len(stream.getbuffer()): msgs.append(w.receive(stream))
            assert msgs[-1][0]==w.ERROR and int.from_bytes(msgs[-1][-1],'little')==code
    print('PASS 8 failure/ownership cases (including missing ACK, bad CRC, timeout, disconnect)')


def compile_engine(exe, *flags):
    subprocess.run([os.environ.get('CC','gcc'),'-std=c11','-O2','-Wall','-Wextra','-Werror',
                    *flags,'-I',here,here/'batch.c',tests/'backend.c','-o',exe],check=True)


def test_small_profiles(exe):
    # Direct C fixtures: 1440-byte pair ends with a short read, cost uses 12
    # bits for K=3, and lane counts straddle both ends of the supported range.
    width,height,window = 80,9,3
    a = bytes(i % 256 for i in range(width*height))
    b = a[::-1]
    for lanes in (1, 5, 33, 64):
        macros = dict(WIDTH=width, HEIGHT=height, WINDOW=window, CORES=1,
                      LANES=lanes, MAX_PAIRS=1, COST_BITS=12, DISP_BITS=max(1,(lanes-1).bit_length()))
        compile_engine(exe, *(f'-DSAD_{k}={v}' for k,v in macros.items()))
        stream,_ = run(exe,w.packet(w.BEGIN,1)+w.packet(w.PAIR,0,a+b)+w.packet(w.RUN,1)+w.packet(w.ACK,0))
        for i in [1,0]: assert w.receive(stream)==(w.OK,w.SESSION,i,b'')
        kind,sid,idx,p = w.receive(stream)
        assert (kind,sid,idx)==(w.MAP,w.SESSION,0)
        expected = bytes((a[i]^(b[i]>>1))%lanes if i//width>=window-1 and
                         i%width>=window+lanes-2 and i%113 else 255 for i in range(len(a)))
        assert p[16:]==expected and w.receive(stream)==(w.OK,w.SESSION,0,b'') and not stream.read()
        stream,_ = run(exe,w.packet(w.BEGIN,2))
        assert w.receive(stream)==(w.ERROR,w.SESSION,2,(3).to_bytes(4,'little'))
    print('PASS small C profiles: 1/5/33/64 lanes, short chunks, max_pairs and full map CRCs')


if __name__=='__main__':
    if not __debug__: raise SystemExit('requires assertions')
    with tempfile.TemporaryDirectory() as tmp:
        exe=Path(tmp)/'batch-test.exe'
        test_small_profiles(exe)
        root = here.parents[1]
        subprocess.run([sys.executable,root/'scripts/sad_profile.py','isp1362','--format','c',
                        '--output',Path(tmp)/'sad_geometry.h'],check=True,
                       env={**os.environ,'SAD_PROFILES':str(tests/'golden_profiles.json')})
        compile_engine(exe, '-I', tmp)
        for count in ([1,3,100] if '--full' in sys.argv else [1,3]): test(exe,count)
