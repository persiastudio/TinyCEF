with(obj_tinycef_tab)
{
	instance_destroy();
}

instance_destroy(obj_tinycef_left_arrow);
instance_destroy(obj_tinycef_homepage);
instance_destroy(obj_tinycef_right_arrow);
instance_destroy(obj_tinycef_bookmarks);
instance_destroy(obj_tinycef_reload);
instance_destroy(obj_tinycef_new_tab);

tinycef_tabs_cleanup();

if ShTopMn == 0
{
	ShTopMn = 1;
}