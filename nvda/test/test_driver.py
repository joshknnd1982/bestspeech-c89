"""Tests of the BeSTspeech NVDA driver against stand-in NVDA modules
(fakenvda/) and the real engine, built as a shared library (run.sh)."""
import ctypes
import os
import random
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "fakenvda"))
sys.path.insert(0, os.path.join(HERE, "build"))

import nvwave  # noqa: E402
from logHandler import log  # noqa: E402
from synthDriverHandler import synthIndexReached, synthDoneSpeaking  # noqa: E402
from speech.commands import (  # noqa: E402
	IndexCommand, CharacterModeCommand, BreakCommand, PitchCommand, RateCommand, _Prosody)
import bestspeech  # noqa: E402

FAILS = []


def check(cond, msg):
	if not cond:
		FAILS.append(msg)
		print("FAIL", msg)


# --- direct access to the engine DLL -----------------------------------------
dll = bestspeech._loadDll()
dll.bnv_phonemes.restype = ctypes.c_int
dll.bnv_phonemes.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p, ctypes.c_int]
H = dll.bnv_open()


def direct(text, volume=100):
	"""(audio bytes, [(mark, byte position)]) for engine text"""
	audio = bytearray()
	marks = []

	def cb(user, samples, count, mark):
		if count > 0:
			audio.extend(ctypes.string_at(samples, count * 2))
		else:
			marks.append((mark, len(audio)))
		return 0
	c = bestspeech.AUDIO_CALLBACK(cb)
	rc = dll.bnv_speak(H, text.encode("ascii"), volume, c, None)
	assert rc == 0, rc
	return bytes(audio), marks


# --- driver harness -----------------------------------------------------------
events = []
evLock = threading.Lock()


def onIndex(synth=None, index=None):
	with evLock:
		events.append(("index", index, len(synth._player.played)))


def onDone(synth=None):
	with evLock:
		events.append(("done", None, len(synth._player.played)))


synthIndexReached.register(onIndex)
synthDoneSpeaking.register(onDone)

synth = bestspeech.SynthDriver()
synth.loadSettings()
_Prosody.synth = synth


def run(seq, timeout=60):
	"""speak seq, wait for synthDoneSpeaking; returns (audio, events)"""
	with evLock:
		del events[:]
	start = len(synth._player.played)
	synth.speak(seq)
	t = time.time()
	while time.time() - t < timeout:
		with evLock:
			if events and events[-1][0] == "done":
				break
		time.sleep(0.005)
	else:
		check(False, "no synthDoneSpeaking for %r" % (seq[:3],))
	time.sleep(0.02)
	with evLock:
		ev = [(k, i, p - start) for k, i, p in events]
	return bytes(synth._player.played[start:]), ev


def utteranceText(seq):
	"""the engine text the driver builds for a sequence with one utterance"""
	captured = []
	q = synth._queue
	synth._queue = type("Q", (), {"put": lambda self, job: captured.append(job)})()
	try:
		synth.speak(seq)
	finally:
		synth._queue = q
	items = captured[0][0]
	utts = [it[1] for it in items if it[0] == "utt"]
	return [u.text() for u in utts], items


SAY_ALL = [
	"The quick brown fox jumps over the lazy dog.",
	"It was the best of times, it was the worst of times,",
	"it was the age of wisdom, it was the age of foolishness.",
	"Chapter 2",
	"On the 3rd of March 1995, Dr. Smith paid $42.50 for 3 books.",
	"(Quoted) \"text\" with - dashes - and; semicolons: here",
	"Email me at someone@example.com or call 555-1234.",
	"Last line without punctuation",
]


def test_basic():
	audio, ev = run(["Hello world."])
	check(len(audio) > 11025, "basic: audio produced (%d bytes)" % len(audio))
	check([e[0] for e in ev] == ["done"], "basic: one done notification: %r" % ev)
	texts, _items = utteranceText(["Hello world."])
	check(len(texts) == 1 and texts[0].endswith("Hello world. ~|"), "basic: text ends with ~|: %r" % texts)
	ref, _m = direct(texts[0])
	check(audio == ref, "basic: driver audio equals engine audio for its text")


def test_say_all():
	seq = []
	for i, line in enumerate(SAY_ALL):
		seq.append(line)
		seq.append(IndexCommand(100 + i))
	texts, items = utteranceText(seq)
	check(len(texts) == 1, "say all: one utterance (%d)" % len(texts))
	audio, ev = run(seq)
	idx = [e for e in ev if e[0] == "index"]
	check([e[1] for e in idx] == [100 + i for i in range(len(SAY_ALL))],
		"say all: all indexes in order: %r" % [e[1] for e in idx])
	check(ev[-1][0] == "done", "say all: done last")
	# each index fires after the audio before its mark has been played
	ref, marks = direct(texts[0])
	check(audio == ref, "say all: audio equals engine audio of the utterance")
	for (k, pos), e in zip(marks, idx):
		check(e[2] >= pos, "say all: index %d fired at %d before its audio position %d" % (e[1], e[2], pos))
	check(idx[-1][2] == len(audio), "say all: last index after all audio")
	# the marks do not change the audio (for ordinary text)
	plain, _ = direct(texts[0].replace("~i", "~X").split("~X")[0] if False else _stripMarks(texts[0]))
	check(plain == ref, "say all: marks do not change the audio")


def _stripMarks(t):
	import re
	return re.sub(r"~i\d+\]", "", t)


def test_index_positions():
	seq = [IndexCommand(1), "First part,", IndexCommand(2), ", ", IndexCommand(3), "second part", IndexCommand(4)]
	texts, items = utteranceText(seq)
	check(items[0] == ("index", 1), "positions: leading index before the utterance: %r" % (items[0],))
	check(texts[0].count("~i") == 1, "positions: indexes 2 and 3 share one mark: %r" % texts)
	check(items[-1] == ("index", 4), "positions: trailing index after the utterance")
	audio, ev = run(seq)
	check([e[1] for e in ev if e[0] == "index"] == [1, 2, 3, 4], "positions: order %r" % ev)
	first = [e for e in ev if e[1] == 1][0]
	check(first[2] <= 8, "positions: index 1 before any audio (%d)" % first[2])
	two = [e for e in ev if e[1] == 2][0]
	check(0 < two[2] < len(audio), "positions: index 2 inside the audio")
	# only indexes, no text
	audio, ev = run([IndexCommand(7), IndexCommand(8)])
	check([e[1] for e in ev if e[0] == "index"] == [7, 8] and ev[-1][0] == "done", "positions: index-only sequence")
	audio, ev = run([" ", ",", IndexCommand(9)])
	check([e[1] for e in ev if e[0] == "index"] == [9] and ev[-1][0] == "done", "positions: punctuation-only text")


def test_cancel():
	long = " ".join(SAY_ALL * 6)
	seq = []
	for i in range(30):
		seq += [long[i * 40:(i + 1) * 40], IndexCommand(i)]
	with evLock:
		del events[:]
	synth.speak(seq)
	time.sleep(0.05)
	synth.cancel()
	time.sleep(0.05)
	with evLock:
		n = len(events)
		done = [e for e in events if e[0] == "done"]
	check(not done, "cancel: no done notification after cancel")
	time.sleep(0.3)
	with evLock:
		check(len(events) == n, "cancel: no events after cancel (%d -> %d)" % (n, len(events)))
	audio, ev = run(["After cancel.", IndexCommand(5)])
	check([e[1] for e in ev if e[0] == "index"] == [5] and len(audio) > 0, "cancel: speech works afterwards %r" % ev)


def test_commands():
	synth.pitch = 50
	texts, _ = utteranceText([PitchCommand(offset=30), "A", PitchCommand(), " is a letter."])
	t = texts[0]
	check(t.startswith("~r") and "~f%d]" % bestspeech._pitchToHz(80) in t.split(" A ")[0]
		and "~f%d]" % bestspeech._pitchToHz(50) in t.split(" A ")[1] and t.count("~f") == 2,
		"commands: capital pitch: %r" % t)
	texts, _ = utteranceText(["Letter", PitchCommand(offset=30), "B"])
	check(texts[0].count("~f") == 2 and texts[0].index("~f184]") > texts[0].index("Letter"),
		"commands: pitch change inline: %r" % texts)
	texts, _ = utteranceText([CharacterModeCommand(True), "ab", CharacterModeCommand(False), " word"])
	check("~n1,1]" in texts[0] and "~n1,0]" in texts[0], "commands: character mode: %r" % texts)
	texts, _ = utteranceText([CharacterModeCommand(True), "x"])
	check("~n1,1]" in texts[0].split("x")[0], "commands: character mode at start goes into the prefix")
	audio1, _ = run([CharacterModeCommand(True), "ab"])
	audio2, _ = run(["ab"])
	check(audio1 != audio2, "commands: character mode spells")
	texts, items = utteranceText(["one", BreakCommand(250), "two"])
	check([i[0] for i in items] == ["utt", "break", "utt"], "commands: break splits: %r" % items)
	audio, ev = run(["one", BreakCommand(250), "two"])
	check(ev[-1][0] == "done", "commands: break speaks")
	synth.rate = 50
	texts, _ = utteranceText([RateCommand(offset=40), "fast", RateCommand(), " normal"])
	check(texts[0].count("~r") == 2 and " ~r0] " in texts[0], "commands: rate inline: %r" % texts)


def test_settings():
	vals = dict(rate=73, pitch=31, inflection=88, volume=64, headsize="4", excitation="6",
		unvoicedVolume=20, abbreviations=False, phrasePrediction=False, numberProcessing=True,
		embeddedCommands=False)
	for k, v in vals.items():
		setattr(synth, k, v)
	for k, v in vals.items():
		check(getattr(synth, k) == v, "settings: %s round trip (%r)" % (k, getattr(synth, k)))
	texts, _ = utteranceText(["Number 1234567 here"])
	t = texts[0]
	for part in ("~r%d]" % bestspeech._rateToR(73), "~e6]", "~v4]", "~f%d]" % bestspeech._pitchToHz(31),
			"~h%d]" % bestspeech._inflectionToH(88), "~u%d]" % bestspeech._unvoicedToU(20),
			"~n10,1]", "~~1,1]", "1,234,567"):
		check(part in t, "settings: %s in %r" % (part, t))
	synth.headsize = "9"
	check(synth.headsize == "4", "settings: invalid head size ignored")
	# volume scales the samples
	synth.volume = 100
	a100, _ = run(["Volume test."])
	synth.volume = 50
	a50, _ = run(["Volume test."])
	import array
	s100 = array.array("h", a100)
	s50 = array.array("h", a50)
	check(len(s100) == len(s50) and all(abs(x // 2 - y) <= 1 for x, y in zip(s100, s50)),
		"settings: volume 50 halves the samples")
	synth.volume = 0
	a0, _ = run(["Volume test."])
	check(not any(a0), "settings: volume 0 is silent")
	synth.volume = 100
	# rate: monotonic speed
	lens = []
	for r in (0, 25, 50, 75, 100):
		synth.rate = r
		a, _ = run(["The quick brown fox jumps over the lazy dog."])
		lens.append(len(a))
	check(all(x > y for x, y in zip(lens, lens[1:])), "settings: faster with higher rate %r" % lens)
	# defaults again
	for k, v in dict(rate=50, pitch=50, inflection=50, volume=100, headsize="1", excitation="3",
			unvoicedVolume=50, abbreviations=True, phrasePrediction=True, numberProcessing=False).items():
		setattr(synth, k, v)


def test_text():
	texts, _ = utteranceText(["a~r5]b ~c35] ~~1,1] x"])
	check("~r5]" not in texts[0] and "~c" not in texts[0] and texts[0].count("tilde") == 4,
		"text: user ~ is spoken, not a command: %r" % texts)
	texts, _ = utteranceText(["café “quoted” — naïve €5 日本"])
	check(all(ord(c) < 128 for c in texts[0]), "text: ASCII only: %r" % texts)
	audio, ev = run(["café “quoted” — naïve €5 日本 \x00\x07 end"])
	check(ev[-1][0] == "done", "text: unicode and control characters")
	texts, _ = utteranceText(["one", IndexCommand(1), CharacterModeCommand(True), "~", IndexCommand(2), "x"])
	t = texts[0]
	check("~n1,0] ~i0]tilde ~n1,1]" in t and "~i1]x" in t and t.count("~n1,0]") == 1,
		"text: mark after a spelled tilde, not inside the command: %r" % t)
	audio, ev = run(["one", IndexCommand(1), CharacterModeCommand(True), "~", IndexCommand(2), "x"])
	check([e[1] for e in ev if e[0] == "index"] == [1, 2], "text: indexes around a spelled tilde %r" % ev)
	synth.embeddedCommands = True
	synth.numberProcessing = True
	texts, _ = utteranceText(["a", IndexCommand(3), "~r12345] 123456 b"])
	check("~r12345]" in texts[0] and "123,456" in texts[0] and "~r12345] ~i0]123,456" in texts[0],
		"text: numbers and marks skip embedded commands: %r" % texts)
	synth.numberProcessing = False
	texts, _ = utteranceText(["a ~r5] b"])
	check("~r5]" in texts[0], "text: embedded commands allowed")
	audio, ev = run(["~c35] escape changed #r100] slow"])
	audio2, ev = run(["Hello."])
	synth.embeddedCommands = False
	audio3, ev = run(["Hello."])
	check(audio2 == audio3, "text: an embedded ~c does not affect the next utterance")
	audio, ev = run(["", "   "])
	check(ev == [("done", None, 0)], "text: empty sequence: %r" % ev)


def test_stress():
	rnd = random.Random(5)
	words = " ".join(SAY_ALL).split()
	for n in range(150):
		seq = []
		for k in range(rnd.randint(0, 6)):
			c = rnd.random()
			if c < 0.5:
				seq.append(" ".join(rnd.choice(words) for _ in range(rnd.randint(1, 8))))
			elif c < 0.75:
				seq.append(IndexCommand(n * 10 + k))
			elif c < 0.85:
				seq.append(CharacterModeCommand(rnd.random() < 0.5))
			elif c < 0.95:
				seq.append(PitchCommand(offset=rnd.randint(-20, 30)))
			else:
				seq.append(BreakCommand(rnd.randint(0, 100)))
		synth.speak(seq)
		r = rnd.random()
		if r < 0.3:
			synth.cancel()
		elif r < 0.4:
			synth.rate = rnd.randint(0, 100)
		time.sleep(rnd.random() * 0.01)
	synth.cancel()
	audio, ev = run(["Still working.", IndexCommand(1)])
	check([e[1] for e in ev if e[0] == "index"] == [1], "stress: speech works afterwards %r" % ev)
	synth.rate = 50


def main():
	t0 = time.time()
	for name, fn in sorted(globals().items()):
		if name.startswith("test_"):
			n = len(FAILS)
			fn()
			print("%-22s %s" % (name, "ok" if len(FAILS) == n else "FAILED"))
	synth.terminate()
	dll.bnv_close(H)
	check(not log.errors, "no errors logged: %r" % log.errors)
	print("%d failures (%.1f s)" % (len(FAILS), time.time() - t0))
	return 1 if FAILS else 0


if __name__ == "__main__":
	sys.exit(main())
