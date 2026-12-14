class Action:
	def __init__(self):
		self.handlers = []

	def register(self, h):
		self.handlers.append(h)

	def unregister(self, h):
		self.handlers.remove(h)

	def notify(self, **kw):
		for h in list(self.handlers):
			h(**kw)
