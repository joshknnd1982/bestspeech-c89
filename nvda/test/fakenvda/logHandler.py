import sys


class _Log:
	def __init__(self):
		self.errors = []

	def debugWarning(self, msg, exc_info=False):
		pass

	def warning(self, msg, exc_info=False):
		sys.stderr.write("warning: %s\n" % msg)

	def error(self, msg, exc_info=False):
		import traceback
		self.errors.append(msg)
		sys.stderr.write("error: %s\n" % msg)
		if exc_info:
			traceback.print_exc()


log = _Log()
