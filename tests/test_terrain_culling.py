import importlib.util
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

spec = importlib.util.spec_from_file_location('culling', Path(__file__).parents[1] / 'scripts/check_terrain_culling.py')
culling = importlib.util.module_from_spec(spec)
spec.loader.exec_module(culling)


def write_recording(path, baseline=False):
    header = 'frame,gl_errors,terrain_triangles,terrain_total_triangles,eye_x,eye_y,eye_z,travel_x,travel_z\n'
    rows = []
    for frame in range(600):
        triangles = 12
        if baseline:
            triangles = 24
        elif frame // 60 in (1, 9):
            triangles = 0
        rows.append(f'{frame},0,{triangles},24,0,0,0,0,0\n')
    path.write_text(header + ''.join(rows))


class ArtifactBoundaryTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name).resolve() / 'artifacts'
        self.root.mkdir()
        self.outside = Path(directory.name) / 'outside.csv'
        write_recording(self.outside)
        root_patch = patch.object(culling, 'ARTIFACT_ROOT', self.root)
        root_patch.start()
        self.addCleanup(root_patch.stop)
        write_recording(self.root / 'after.csv')

    def test_rejects_recording_outside_artifact_directory(self):
        with self.assertRaises(ValueError):
            culling.read_rows(self.outside)

    def test_rejects_relative_traversal(self):
        with self.assertRaises(ValueError):
            culling.read_rows('../outside.csv')

    def test_rejects_symlink_to_outside_recording(self):
        (self.root / 'link.csv').symlink_to(self.outside)
        with self.assertRaises(ValueError):
            culling.read_rows('link.csv')

    def test_accepts_relative_and_absolute_contained_recordings(self):
        self.assertEqual(len(culling.read_rows('after.csv')), 600)
        self.assertEqual(culling.read_rows('after.csv'), culling.read_rows(self.root / 'after.csv'))

    def test_rejects_wrong_file_type(self):
        (self.root / 'input.txt').write_text('not a recording')
        with self.assertRaises(ValueError):
            culling.read_rows('input.txt')

    def prepare_comparison(self):
        write_recording(self.root / 'before.csv', baseline=True)
        for frame in range(59, 600, 60):
            for side in ('before', 'after'):
                (self.root / f'{side}.csv.{frame}.jpg').write_bytes(b'rendered frame')

    def test_validates_complete_comparison(self):
        self.prepare_comparison()
        culling.check('after.csv', 'before.csv')

    def test_rejects_image_symlink_escape(self):
        self.prepare_comparison()
        image = self.root / 'before.csv.59.jpg'
        image.unlink()
        image.symlink_to(self.outside)
        with self.assertRaises(ValueError):
            culling.check('after.csv', 'before.csv')

    def test_rejects_output_image_symlink_escape(self):
        self.prepare_comparison()
        image = self.root / 'after.csv.59.jpg'
        image.unlink()
        image.symlink_to(self.outside)
        with self.assertRaises(ValueError):
            culling.check('after.csv', 'before.csv')

    def test_detects_changed_image(self):
        self.prepare_comparison()
        (self.root / 'after.csv.59.jpg').write_bytes(b'changed frame')
        with self.assertRaisesRegex(ValueError, 'Rendered image differs'):
            culling.check('after.csv', 'before.csv')


if __name__ == '__main__':
    unittest.main()
