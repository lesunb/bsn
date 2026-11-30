#!/usr/bin/env python
import subprocess
import time
import unittest

import rospy
import rostest
from archlib.srv import DataAccessRequest, DataAccessRequestResponse
from archlib.srv import EngineRequest, EngineRequestResponse


class StartupFailure(unittest.TestCase):
    def check_exit(self, executable, namespace, timeout, services=()):
        prefix = '/' + namespace
        attribute = 'cost' if executable == 'cost_engine' else 'reliability'
        for key, value in [('frequency', 1.0), ('kp', 50.0),
                           ('qos_attribute', attribute),
                           ('adaptation_parameter', attribute)]:
            rospy.set_param(prefix + '/' + key, value)
        handles = []
        proc = None
        try:
            for name, kind, callback in services:
                handles.append(rospy.Service(prefix + '/' + name, kind, callback))
            package = 'enactor' if executable == 'enactor' else 'adaptation_engine'
            proc = subprocess.Popen(['rosrun', package, executable,
                                     '__ns:=' + prefix, '__name:=startup_probe'])
            deadline = time.time() + timeout
            while proc.poll() is None and time.time() < deadline:
                time.sleep(0.1)
            self.assertIsNotNone(proc.poll(), 'Node stayed alive after startup failure')
            self.assertEqual(
                0, proc.returncode,
                'Node exited with code {} instead of shutting down normally'.format(proc.returncode))
        finally:
            if proc is not None and proc.poll() is None:
                proc.terminate()
                deadline = time.time() + 2.0
                while proc.poll() is None and time.time() < deadline:
                    time.sleep(0.05)
                if proc.poll() is None:
                    proc.kill()
                proc.wait()
            for service in handles:
                service.shutdown()
            rospy.delete_param(prefix)

    def test_engine_stops_without_data_access(self):
        self.check_exit('reli_engine', 'engine_no_data', 22.0)

    def test_engine_stops_when_formula_remains_empty(self):
        self.check_exit('reli_engine', 'engine_empty_formula', 20.0, [
            ('DataAccessRequest', DataAccessRequest,
             lambda req: DataAccessRequestResponse(content=''))])

    def test_cost_engine_stops_without_data_access(self):
        self.check_exit('cost_engine', 'cost_engine_no_data', 22.0)

    def test_cost_engine_stops_when_formula_remains_empty(self):
        self.check_exit('cost_engine', 'cost_engine_empty_formula', 20.0, [
            ('DataAccessRequest', DataAccessRequest,
             lambda req: DataAccessRequestResponse(content=''))])

    def test_controller_stops_without_engine(self):
        self.check_exit('enactor', 'controller_no_engine', 17.0)

    def test_controller_stops_without_data_access(self):
        self.check_exit('enactor', 'controller_no_data', 17.0, [
            ('EngineRequest', EngineRequest,
             lambda req: EngineRequestResponse(content='reliability'))])


if __name__ == '__main__':
    rospy.init_node('startup_failure_test')
    rostest.rosrun('adaptation_engine', 'startup_failure', StartupFailure)
