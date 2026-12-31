import unittest

from check_public_assets import is_excluded


class PublicAssetTests(unittest.TestCase):
    def test_excludes_known_asset_paths_and_hardware_formats(self):
        for path in (
            "BEAR_Module/hardware/README.md",
            "BEAR-Module-9704-by-Telemetry-Station.pdf",
            "marketing/bear-9704/BEAR-Module-9704-by-Telemetry-Station.pdf",
            "board/TEST.KICAD_PCB",
            "other/model.STEP",
            "fab/board.drl",
        ):
            with self.subTest(path=path):
                self.assertTrue(is_excluded(path))

    def test_preserves_customer_documentation_and_source(self):
        for path in (
            "BEAR_Module/docs/03_Hardware_Interface.md",
            "BEAR_Module/datasheet/BEAR-9704_Datasheet.md",
            "Telemetry_Station_SDK/src/ts_activation.c",
        ):
            with self.subTest(path=path):
                self.assertFalse(is_excluded(path))


if __name__ == "__main__":
    unittest.main()
