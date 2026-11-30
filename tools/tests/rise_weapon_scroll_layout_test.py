from pathlib import Path
import unittest


class WeaponScrollLayoutTest(unittest.TestCase):
    def test_layout_moves_the_dedicated_view_without_moving_its_children(self):
        root = Path(__file__).resolve().parents[2]
        source = (root / "runtime/src/loader/rise_weapon_scroll_layout.lua.h").read_text()
        self.assertIn("get_refGuiHud_WeaponTechniqueMySet()", source)
        self.assertIn("get_field('pnl_WeaponTechniqueMyset')", source)
        self.assertEqual(source.count("create_hud_transform(true)"), 1)
        self.assertIn("return apply(component and component:call('get_View()'), dx, dy)", source)
        self.assertNotIn("-dx", source)
        self.assertNotIn("-dy", source)
        self.assertNotIn("GuiHud_QuestTarget", source)
        self.assertNotIn("_ActionPanel", source)
        self.assertFalse((root / "runtime/src/loader/rise_quest_layout.lua.h").exists())


if __name__ == "__main__":
    unittest.main()
