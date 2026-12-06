        if (bp.type != nullptr)
        {
            const int fType = static_cast<int>(bp.type->load());
            if (fType == 1 || fType == 2 || fType == 5 || fType == 6)
                return true;
        }
