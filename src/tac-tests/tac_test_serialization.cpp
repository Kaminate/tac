#include "tac_tests.h"

#include "tac-std-lib/dataprocess/tac_serialization.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/error/tac_error_handling.h"

void Tac::StreamUnitTest()
{
  WriteStream writeStream;
  writeStream.WriteBytes( nullptr, 0 );
  writeStream.Write( 42 );
  writeStream.WriteBytes( nullptr, 0 );
  writeStream.Write( 7 );
  TAC_ASSERT( writeStream.Size() == 2 * sizeof( int ) );

  ReadStream readStream
  {
    .mBytes { ( const char* )writeStream.Data(), writeStream.Size() },
  };

  Errors errors;
  readStream.ReadBytes( nullptr, 0, errors );
  TAC_ASSERT( readStream.Read< int >( errors ) == 42 );
  TAC_ASSERT( readStream.Read< int >( errors ) == 7 );
  readStream.ReadBytes( nullptr, 0, errors ); // At the end
  TAC_ASSERT( !errors );

  // Reading past the end is an error, not an assert
  readStream.Read< int >( errors );
  TAC_ASSERT( errors );
}
