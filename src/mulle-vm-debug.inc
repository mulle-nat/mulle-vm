//
//  mulle-vm-debug.inc
//  mulle-vm
//
//  Copyright (c) 2026 Nat! - Mulle kybernetiK.
//  All rights reserved.
//
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//
//  Redistributions of source code must retain the above copyright notice, this
//  list of conditions and the following disclaimer.
//
//  Redistributions in binary form must reproduce the above copyright notice,
//  this list of conditions and the following disclaimer in the documentation
//  and/or other materials provided with the distribution.
//
//  Neither the name of Mulle kybernetiK nor the names of its contributors
//  may be used to endorse or promote products derived from this software
//  without specific prior written permission.
//
//  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
//  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
//  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
//  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
//  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
//  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
//  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
//  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
//  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
//  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
//  POSSIBILITY OF SUCH DAMAGE.
//

// Static memory pool - 32 pages of pagesize bytes each
#ifndef DEBUG_N_PAGES
# define DEBUG_N_PAGES    32
#endif
#ifndef DEBUG_PAGE_SIZE
# define DEBUG_PAGE_SIZE  8
#endif

#ifndef DEBUG_N_PAGES
# define DEBUG_N_PAGES    32
#endif
#ifndef DEBUG_PAGE_SIZE
# define DEBUG_PAGE_SIZE  8
#endif

// stupid: for tests we need two vms so each with different memory


static char   debug_memory_pool[DEBUG_N_PAGES][DEBUG_PAGE_SIZE];
static int    debug_page_used[DEBUG_N_PAGES] = {0};  // Track which pages are in use

// Allocator function
static void   *debug_alloc_pages(size_t size)
{
    // Round up to nearest page size
    size_t pages_needed = (size + DEBUG_PAGE_SIZE - 1) / DEBUG_PAGE_SIZE;

    // Check if we have enough free pages
    if (pages_needed > DEBUG_N_PAGES) {
        abort();  // Out of memory
    }

    // Find contiguous free pages
    for (int i = 0; i <= DEBUG_N_PAGES - pages_needed; i++) {
        int found = 1;
        for (int j = 0; j < pages_needed; j++) {
            if (debug_page_used[i + j]) {
                found = 0;
                break;
            }
        }

        if (found) {
            // Mark pages as used
            for (int j = 0; j < pages_needed; j++) {
                debug_page_used[i + j] = 1;
            }

            // Return pointer to first page
            return &debug_memory_pool[i][0];
        }
    }

    // No contiguous space found
    abort();  // Out of memory
}

// Free function
static int   debug_free_pages( void *p, size_t size)
{
    // Round up to nearest page size
    size_t pages_needed = (size + DEBUG_PAGE_SIZE - 1) / DEBUG_PAGE_SIZE;

    // Find the starting page
    int page_index = (char *)p - &debug_memory_pool[0][0];
    if (page_index % DEBUG_PAGE_SIZE != 0)
    {
        fprintf( stderr, "invalid pointer");
        abort();
    }

    page_index /= DEBUG_PAGE_SIZE;

    // Check bounds
    if (page_index >= DEBUG_N_PAGES || page_index + pages_needed > DEBUG_N_PAGES)
    {
        fprintf( stderr, "invalid pointer or size");
        abort();
    }

    // Mark pages as free
    for (int i = 0; i < pages_needed; i++) {
        if (!debug_page_used[page_index + i])
        {
            fprintf( stderr,"page not allocated");
            abort();
        }
        debug_page_used[page_index + i] = 0;
    }

    return 0;  // Success
}


static void   debug_check_vm( struct mulle_vm *vm)
{
   for( int i = 0; i < DEBUG_N_PAGES; i++)
   {
      if( debug_page_used[ i] != 0)
      {
         printf( "** page %d still in use\n", i);
      }
   }
}


struct mulle_vm_config   mulle_vm_debug_config =
{
   .shutdown    = debug_check_vm,
   .skew        = MULLE__VM_SKEW_DEFAULT
};


struct mulle_ospage_allocator    mulle_debug_ospage_allocator =
{
   .alloc     = debug_alloc_pages,
   .free      = debug_free_pages,
   .pagesize  = DEBUG_PAGE_SIZE
};


MULLE_C_CONSTRUCTOR( load)
static void   load( void)
{
   mulle_vm_set_ospage_allocator( &mulle_debug_ospage_allocator);
   mulle_vm_set_ospage_cachesize( 0);
}

