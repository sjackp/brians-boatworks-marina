namespace gearPickerUI {
void visible(bool on) {
    using namespace feedback;
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(gearList,!on);
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(gearPicker,on);
    switchTo(gearTitle,on?gearTitles[marina.picker-1]:0);
    if(!on) {switchTo(gearId,0);}
}
}
