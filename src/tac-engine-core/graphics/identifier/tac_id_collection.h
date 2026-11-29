#if 0
#pragma once

#include "src/common/containers/tac_vector.h"

namespace Tac
{

  struct IdCollection
  {
    ~IdCollection();

    auto Alloc() -> int;
    void   Free( int );
    auto size() const -> int          { return mSize; }

    // Iterate through allocated ids
    int*       begin()           { return mDense; }
    auto begin() const -> const int*     { return mDense; }
    int*       end()             { return mDense + mSize; }
    auto end() const -> const int*       { return mDense + mSize; }

  private:
    void   reserve( int );

    int    mCapacity {};
    int    mSize     {};
    int*   mDense    {};
    int*   mSparse   {};
  };

  void UnitTestIdCollection();

} // namespace Tac

#endif
