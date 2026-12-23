#ifdef SERVER
// One file per player per calendar month. Days are numbered from 1.
class DCRCheckInRecord
{
    ref array<int> NormalDays = new array<int>;
    ref array<int> PremiumDays = new array<int>;
}
#endif
