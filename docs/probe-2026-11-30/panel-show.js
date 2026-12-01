/**
 * <summary>Switches the panel with id 3 to always visible.</summary>
 * <remarks>
 * Probe step 2c. The owner's only panel is already on auto hide, so the probe
 * tests the switch the other way and back (panel-autohide.js). "none" is not a
 * named mode in the setter; any unknown string falls back to always visible,
 * which is the documented way to ask for it.
 * </remarks>
 */
var p = panelById(3);
p.hiding = "none";
print("panel 3 hiding=" + p.hiding + "\n");
