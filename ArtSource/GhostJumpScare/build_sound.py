"""Original, sample-free horror sting. Python standard library only."""
import array
import hashlib
import json
import math
import random
import shutil
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent
SR = 48000
DURATION = 2.8
RNG = random.Random(19970812)
TAU = 2 * math.pi


def bandpass(samples, frequency, q):
    w = TAU * frequency / SR
    alpha = math.sin(w) / (2 * q)
    a0 = 1 + alpha
    b0, b2 = alpha / a0, -alpha / a0
    a1, a2 = -2 * math.cos(w) / a0, (1 - alpha) / a0
    x1 = x2 = y1 = y2 = 0.0
    result = array.array('d')
    for x in samples:
        y = b0 * x + b2 * x2 - a1 * y1 - a2 * y2
        result.append(y)
        x2, x1, y2, y1 = x1, x, y1, y
    return result


def make():
    n = int(SR * DURATION)
    noise = array.array('d', (RNG.uniform(-1, 1) for _ in range(n)))
    breath = bandpass(noise, 2350, 1.1)
    snarl = bandpass(noise, 1050, 1.7)
    crack = bandpass(noise, 4400, .65)
    dry = array.array('d', [0.0]) * n
    phase = subphase = 0.0
    for i in range(n):
        t = i / SR
        if t > 1.5:
            continue
        # Fast dark impact with a downward pitch sweep and brief noisy snap.
        subphase += TAU * (44 + 125 * math.exp(-t * 15)) / SR
        attack = min(1.0, t / .0018)
        hit = (.75 * math.sin(subphase) + .23 * math.sin(subphase * 1.47)) * math.exp(-t * 9)
        hit += .72 * noise[i] * math.exp(-t * 72)
        hit += .45 * crack[i] * math.exp(-t * 23)
        # Nonverbal, synthetic shriek: unstable harmonics, breath and throat flutter.
        st = max(0.0, t - .018)
        gate = min(1, st / .016)
        envelope = gate * math.exp(-st * 3.0) * max(0, min(1, (1.25-st) / .25))
        f0 = 310 + 470 * (1-math.exp(-st * 32)) * math.exp(-st * 1.2)
        f0 *= 1 + .033 * math.sin(TAU * 11.7 * st) + .013 * math.sin(TAU * 37.1 * st)
        phase += TAU * f0 / SR
        voiced = 0.0
        for h in range(1, 12):
            frequency = f0 * h
            formant = .15 + 1.0*math.exp(-((frequency-1200)/500)**2)
            formant += .7*math.exp(-((frequency-2550)/650)**2)
            voiced += math.sin(phase*h + .22*math.sin(phase*.51+h)) * formant / (h**.7)
        flutter = .75 + .25 * math.sin(TAU * 42 * st + .4*math.sin(TAU * 7*st))
        scream = math.tanh((voiced * .75 + breath[i] * .85 + snarl[i] * .7) * 1.9)
        # Inharmonic metal resonance makes the attack read as a supernatural sting.
        metal = sum(math.sin(TAU*f*t + .11*math.sin(TAU*83*t)) for f in (731, 1117, 1673, 2491))
        metal *= .095 * math.exp(-t*7)
        dry[i] = attack * (hit * .66 + scream * envelope * flutter * .66 + metal)
    # A compact, decaying room reflection tail; no long silence before the event.
    wet = array.array('d', [0.0]) * n
    for tap, delay in enumerate((.031, .047, .071, .103, .149, .211, .293, .401, .557, .733, .947, 1.183)):
        offset = round(delay * SR)
        gain = .23 * math.exp(-delay * 2.25) * (-1 if tap % 3 == 1 else 1)
        memory = 0.0
        cutoff = .25 / (1 + delay * 2)
        for i in range(offset, n):
            memory += cutoff * (dry[i-offset] - memory)
            wet[i] += memory * gain
    output = array.array('d')
    previous_x = previous_y = 0.0
    for i, (x, reverb) in enumerate(zip(dry, wet)):
        mixed = math.tanh((x + reverb) * 1.12)
        # DC blocker and a smooth 240 ms tail fade avoid click artefacts.
        y = mixed - previous_x + .9975*previous_y
        previous_x, previous_y = mixed, y
        fade = min(1.0, (n-1-i) / (.24*SR))
        output.append(y * max(0, fade))
    peak = max(abs(x) for x in output)
    target = 10 ** (-1.5/20)
    output = array.array('d', (x * target / peak for x in output))
    pcm = array.array('h', (round(x * 32767) for x in output))
    destination = ROOT / 'S_GhostJumpScare_01.wav'
    with wave.open(str(destination), 'wb') as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(SR)
        wav.writeframes(pcm.tobytes())
    project_copy = ROOT.parents[1] / 'Content/Art/Generated/shinei/S_GhostJumpScare_01.wav'
    project_copy.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(destination, project_copy)
    stats = {
        'file': destination.name,
        'method': 'Original procedural synthesis; no external recordings or samples',
        'description': 'Immediate impact, synthetic ghost shriek, short dark reverberation',
        'sample_rate_hz': SR, 'channels': 1, 'pcm_bits': 16,
        'duration_seconds': len(pcm)/SR,
        'peak_dbfs': 20*math.log10(max(abs(x) for x in pcm)/32768),
        'rms_dbfs': 20*math.log10(math.sqrt(sum(x*x for x in pcm)/len(pcm))/32768),
        'clipped_samples': sum(abs(x)>=32767 for x in pcm),
        'sha256': hashlib.sha256(destination.read_bytes()).hexdigest(),
        'project_copy': str(project_copy),
    }
    assert stats['clipped_samples'] == 0
    assert pcm[0] == 0 and pcm[-1] == 0
    with wave.open(str(project_copy), 'rb') as check:
        assert check.getframerate() == SR and check.getnframes() == n
    (ROOT / 'generation.json').write_text(json.dumps(stats, ensure_ascii=False, indent=2), encoding='utf-8')
    print(json.dumps(stats, ensure_ascii=False))


if __name__ == '__main__':
    make()
