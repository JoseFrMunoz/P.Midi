"""Extracción pesada (una sola vez por tema) de datos crudos para P.Midi.

Uso: python extract.py <clip.wav> <stems_dir> <out_dir>
Guarda <out_dir>/<nombre>.json con todo lo necesario para calcular métricas después
(sin volver a separar ni transcribir): pulsos, compases, votos de tonalidad, acordes,
notas de Basic Pitch del stem melódico y del bajo, f0 de Melodia del stem melódico y de la voz,
croma y energía por corchea, y ataques del stem melódico.
"""
import sys, os, json, warnings
warnings.filterwarnings("ignore")
os.environ["TF_CPP_MIN_LOG_LEVEL"] = "3"
import numpy as np

clip, stems, out = sys.argv[1], sys.argv[2], sys.argv[3]
name = os.path.splitext(os.path.basename(clip))[0]
os.makedirs(out, exist_ok=True)
P = lambda s: os.path.join(stems, s)
R = {"tema": name}

# ---- pulso y compás (madmom) ----
from madmom.features.beats import RNNBeatProcessor, DBNBeatTrackingProcessor
from madmom.features.downbeats import RNNDownBeatProcessor, DBNDownBeatTrackingProcessor
beats = DBNBeatTrackingProcessor(fps=100, min_bpm=55, max_bpm=190)(RNNBeatProcessor()(clip))
db = DBNDownBeatTrackingProcessor(beats_per_bar=[4], fps=100)(RNNDownBeatProcessor()(clip))
R["beats"] = [round(float(b), 3) for b in beats]
R["downbeat_tracker"] = [[round(float(t), 3), int(k)] for t, k in db]
# tempo alternativo de librosa para contrastar
import librosa
y_mix, sr = librosa.load(clip, sr=22050, mono=True)
R["duracion_s"] = round(len(y_mix) / sr, 2)
R["bpm_librosa"] = round(float(np.atleast_1d(librosa.beat.tempo(y=y_mix, sr=sr))[0]), 1)

# ---- tonalidad: varios perfiles y fuentes ----
import essentia.standard as es
keys = {}
srcs = {"other": P("other.wav"), "mix": clip}
for sname, path in srcs.items():
    a = es.MonoLoader(filename=path, sampleRate=44100)()
    for prof in ["edma", "temperley", "krumhansl", "bgate"]:
        k, s, st = es.KeyExtractor(profileType=prof)(a)
        keys[f"{sname}_{prof}"] = [f"{k} {s}", round(float(st), 3)]
from madmom.features.key import CNNKeyRecognitionProcessor, key_prediction_to_label
keys["mix_madmom_cnn"] = [key_prediction_to_label(CNNKeyRecognitionProcessor()(clip)), None]
keys["other_madmom_cnn"] = [key_prediction_to_label(CNNKeyRecognitionProcessor()(P("other.wav"))), None]
R["tonalidad_votos"] = keys

# ---- acordes (madmom CNN+CRF) en stem melódico y en mezcla ----
from madmom.features.chords import CNNChordFeatureProcessor, CRFChordRecognitionProcessor
for sname, path in srcs.items():
    ch = CRFChordRecognitionProcessor()(CNNChordFeatureProcessor()(path))
    R[f"acordes_{sname}"] = [[round(float(a), 2), round(float(b), 2), str(l)] for a, b, l in ch]

# ---- notas de Basic Pitch ----
from basic_pitch.inference import predict
from basic_pitch import ICASSP_2022_MODEL_PATH
def bp(path, **kw):
    _, _, notes = predict(path, ICASSP_2022_MODEL_PATH, **kw)
    return sorted([[round(float(s), 3), round(float(e), 3), int(p), round(float(a), 3)] for s, e, p, a, *_ in notes])
R["notas_other"] = bp(P("other.wav"), onset_threshold=0.5, frame_threshold=0.3, minimum_note_length=58,
                      minimum_frequency=65, maximum_frequency=2100)
R["notas_bass"] = bp(P("bass.wav"), onset_threshold=0.5, frame_threshold=0.3, minimum_note_length=100,
                     minimum_frequency=27, maximum_frequency=330)

# ---- f0 predominante (Melodia) del stem melódico y de la voz ----
def melodia(path):
    a = es.EqloudLoader(filename=path, sampleRate=44100)()
    f0, conf = es.PredominantPitchMelodia(frameSize=2048, hopSize=128, minFrequency=65, maxFrequency=2100)(a)
    f0 = np.asarray(f0)[::4]  # paso de ~11.6 ms
    midi = np.where(f0 > 0, 69 + 12 * np.log2(np.maximum(f0, 1e-6) / 440.0), 0)
    return [round(float(v), 1) for v in midi]
R["f0_hop_s"] = round(128 * 4 / 44100, 5)
R["f0_other"] = melodia(P("other.wav"))
R["f0_vocals"] = melodia(P("vocals.wav"))

# ---- croma y energía por corchea (medio pulso) ----
bt = np.asarray(beats)
if len(bt) > 2:
    half = np.sort(np.concatenate([bt, (bt[:-1] + bt[1:]) / 2]))
    R["rejilla_corcheas"] = [round(float(t), 3) for t in half]
    yo, _ = librosa.load(P("other.wav"), sr=22050, mono=True)
    C = librosa.feature.chroma_cqt(y=yo, sr=sr, hop_length=512)
    fr = librosa.time_to_frames(half, sr=sr, hop_length=512)
    Cs = librosa.util.sync(C, fr, aggregate=np.mean)
    R["croma_other_corcheas"] = np.round(Cs, 2).T.tolist()
    for st in ["other", "vocals", "bass", "drums"]:
        ys, _ = librosa.load(P(st + ".wav"), sr=22050, mono=True)
        rms = librosa.feature.rms(y=ys, hop_length=512)[0]
        rs = librosa.util.sync(rms[None, :], librosa.time_to_frames(half, sr=sr, hop_length=512), aggregate=np.mean)[0]
        R[f"rms_{st}_corcheas"] = [round(float(v), 4) for v in rs]
    on = librosa.onset.onset_detect(y=yo, sr=sr, hop_length=256, units="time", backtrack=False)
    R["ataques_other"] = [round(float(t), 3) for t in on]

json.dump(R, open(os.path.join(out, f"{name}.json"), "w"), separators=(",", ":"))
print("OK", name, len(R["notas_other"]), "notas other", len(R["notas_bass"]), "notas bajo")
