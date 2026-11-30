#!/usr/bin/env python
import os
import shutil
import signal
import subprocess
import tempfile
import time
import unittest

import roslib.packages
import rostest


class ShutdownSignals(unittest.TestCase):
    def check_shutdown(self, sig):
        directory = tempfile.mkdtemp(prefix='roscomponent_shutdown_')
        process = None
        try:
            nodes = roslib.packages.find_node('archlib', 'shutdown_probe')
            self.assertTrue(nodes, 'shutdown_probe executable not found')
            with open(os.path.join(directory, 'process.log'), 'w+') as log:
                process = subprocess.Popen([
                    nodes[0], '__name:=shutdown_probe_{}'.format(sig),
                    '_marker_directory:=' + directory,
                ], stdout=log, stderr=subprocess.STDOUT)
                deadline = time.time() + 15.0
                ready = os.path.join(directory, 'ready')
                while not os.path.exists(ready) and process.poll() is None and time.time() < deadline:
                    time.sleep(0.05)
                self.assertTrue(os.path.exists(ready), 'Node never entered body()')
                self.assertIsNone(process.poll(), 'Node exited before receiving signal')
                self.assertFalse(os.path.exists(os.path.join(directory, 'teardown')))

                process.send_signal(sig)
                deadline = time.time() + 5.0
                while process.poll() is None and time.time() < deadline:
                    time.sleep(0.05)
                log.seek(0)
                output = log.read()
                self.assertIsNotNone(process.poll(), 'Shutdown exceeded 5 seconds: ' + output)
                self.assertEqual(0, process.returncode, 'Abnormal termination: ' + output)
                marker = os.path.join(directory, 'teardown')
                self.assertTrue(os.path.exists(marker), 'tearDown() was not executed: ' + output)
                with open(marker) as stream:
                    self.assertEqual('teardown', stream.read().strip())
        finally:
            if process is not None and process.poll() is None:
                # Cleanup only: a timeout has already failed the test.
                process.kill()
                process.wait()
            shutil.rmtree(directory)

    def test_sigint_runs_teardown_and_exits_normally(self):
        self.check_shutdown(signal.SIGINT)

    def test_sigterm_runs_teardown_and_exits_normally(self):
        self.check_shutdown(signal.SIGTERM)


if __name__ == '__main__':
    rostest.rosrun('archlib', 'shutdown_signals', ShutdownSignals)
