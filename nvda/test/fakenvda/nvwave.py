"""Stand-in for NVDA's WASAPI WavePlayer: audio is 'played' by a thread at
a multiple of real time; onDone callbacks fire after their audio, in order.
feed() blocks while more than ~0.5 s (scaled) is queued, like the real one."""
import threading
import time

SPEEDUP = 200.0
players = []


class WavePlayer:
	def __init__(self, channels, samplesPerSec, bitsPerSample, outputDevice=None, **kw):
		assert channels == 1 and bitsPerSample == 16 and samplesPerSec == 11025
		self.rate = samplesPerSec
		self.cv = threading.Condition()
		self.q = []                 # [bytes, onDone]
		self.played = bytearray()   # everything played, in order
		self.log = []               # ("audio", nbytes) / ("done", None) / ("stop", None) / ("idle", None)
		self.paused = False
		self.closed = False
		self.feedCalls = 0
		self.t = threading.Thread(target=self._run)
		self.t.daemon = True
		self.t.start()
		players.append(self)

	def _queued(self):
		return sum(len(d) for d, _cb in self.q)

	def feed(self, data, size=None, onDone=None):
		if not isinstance(data, (bytes, bytearray)):
			raise TypeError("bytes expected")
		if size is not None:
			data = data[:size]
		with self.cv:
			self.feedCalls += 1
			self.q.append((bytes(data), onDone))
			self.cv.notify_all()
			while self._queued() > self.rate and not self.closed:
				self.cv.wait(0.01)

	def _run(self):
		while True:
			with self.cv:
				while (not self.q or self.paused) and not self.closed:
					self.cv.wait()
				if self.closed:
					return
				data, cb = self.q[0]
			time.sleep(len(data) / 2.0 / self.rate / SPEEDUP)
			with self.cv:
				if not self.q or self.q[0][0] is not data:
					continue   # stopped meanwhile
				self.q.pop(0)
				self.played += data
				self.log.append(("audio", len(data)))
				self.cv.notify_all()
			if cb:
				self.log.append(("done", None))
				cb()

	def idle(self):
		with self.cv:
			while self.q and not self.closed:
				self.cv.wait(0.01)
			self.log.append(("idle", None))

	def stop(self):
		with self.cv:
			self.q = []
			self.log.append(("stop", None))
			self.cv.notify_all()

	def pause(self, switch):
		with self.cv:
			self.paused = switch
			self.cv.notify_all()

	def close(self):
		with self.cv:
			self.closed = True
			self.cv.notify_all()
