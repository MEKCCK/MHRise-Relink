from pathlib import Path
import unittest


class WeaponScrollLayoutTest(unittest.TestCase):
    def test_layout_targets_weapon_technique_scroll_only(self):
        root = Path(__file__).resolve().parents[2]
        source = (root / "runtime/src/loader/rise_weapon_scroll_layout.lua.h").read_text()
        self.assertIn("get_refGuiHud_WeaponTechniqueMySet()", source)
        self.assertIn("pnl_WeaponTechniqueMyset", source)
        self.assertNotIn("GuiHud_QuestTarget", source)
        self.assertNotIn("_ActionPanel", source)
        self.assertFalse((root / "runtime/src/loader/rise_quest_layout.lua.h").exists())


if __name__ == "__main__":
    unittest.main()
