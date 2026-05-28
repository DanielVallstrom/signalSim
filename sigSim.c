// Module simulating evolution.


/*
    Copyright (C) 2023 Daniel Vallstrom. All rights reserved.

    Unless explicitly acquired and licensed from Licensor under a license
    other than the Reciprocal Public License ("RPL"), the contents of this
    file are subject to the RPL Version 1.1, or subsequent versions as
    allowed by the RPL, and You may not copy or use this file in either
    source code or executable form, except in compliance with the terms
    and conditions of the RPL.

    You should be able to find a copy of the RPL (the "License") in a file
    named LICENSE that should come along with this file; if not, write to
    daniel.vallstrom@gmail.com.

    All software distributed under the License is provided in the hope
    that it will be useful, but WITHOUT ANY WARRANTY; without even the
    implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
    PURPOSE. See the License for more details.
*/


#include "sigSim.h"
#include "common.h"
#include "compilerMacros.h"

#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <math.h>
#include <assert.h>
#include <string.h>
#include <float.h>


// For threads.
//   However, OpenMP could slow down the program a lot, on things
// that should be to some extent embarrassingly parallelizable.
#ifdef OpenMP
//#include <omp.h>
#endif


// Returns a new EvoSimInstance, with arrays NULL, except for
// wealth which can be used for temporary storage, and will be of
// size DefaultPop.
EvoSimInstance * sigSim_newInstance(void)
{
    EvoSimInstance * esi = malloc( sizeof(EvoSimInstance) );

    if ( esi == NULL )
    {
        fprintf( stderr, "\nError: not enough memory.\n\n" );

        return NULL;
    }


    // Set up the settings part. ----------------------------

    esi->settings = malloc( sizeof(Settings) );

    if ( esi->settings == NULL )
    {
        fprintf( stderr, "\nError: not enough memory.\n\n" );

        return NULL;
    }

    esi->settings->verbosityVector = 3;
    esi->settings->verbosityVector |= EvoSimVerbosity_printSeed;
    esi->settings->verbosityVector |= EvoSimVerbosity_printHighQual;
    esi->settings->verbosityVector |= EvoSimVerbosity_printNames;

    esi->settings->seed = time(NULL);
    srand(esi->settings->seed);

    esi->settings->coopSignal = DefaultCoopSignal;
    //esi->settings->coopMaxAtStart = CoopMaxAtStart;

    esi->settings->printPeriod = UndefPrintPeriod;  // Will be set later.

    //esi->settings->coopBound = DefaultCoopBound;

    esi->settings->changeProb = DefaultChangeProb;
    esi->settings->randomSignalProb = DefaultRandomSignalProb;

    //esi->settings->respContri = DefaultRespContri;

    esi->settings->returns = DefaultReturns;

    esi->settings->evoPress = DefaultEvoPress;

    esi->settings->weightPresentation = DefaultWeightPresentation;
    esi->settings->startSpan = DefaultStartSpan;


    // Set up the evo part. ------------------------------

    esi->evo = malloc( sizeof(Evo) );

    if ( esi->evo == NULL )
    {
        fprintf( stderr, "\nError: not enough memory.\n\n" );

        return NULL;
    }

    esi->evo->nrOfRounds = DefaultNrOfRounds;

    esi->evo->pop = sigSim_appropriatePop(esi);

    esi->evo->recSigDiff = DefaultRecSigDiff;
    esi->evo->nrOfSignalerTypes = DefaultNrOfSignalerClasses;
    esi->evo->nrOfSignalTypes = DefaultNrOfSignalClasses;
    esi->evo->resource = DefaultResourceValue;
    esi->evo->highQual = UndefSignaler;  // Will be set later.
    

    // Add 1 to population size iff pop and recSigDiff aren't both
    // odd or even.
    if ( ( esi->evo->pop & 1 )  !=  ( esi->evo->recSigDiff & 1 ) )
    {
        esi->evo->pop += 1;
    }


    esi->evo->wealth = malloc( sizeof(Wealth) * DefaultPop );

    if ( esi->evo->wealth == NULL )
    {
        return NULL;
    }

    esi->evo->wealth[0] = UndefWealth;


    // Allocated later, elsewhere.
    esi->evo->cost = NULL;
    esi->evo->qual = NULL;
    esi->evo->aux  = NULL;
    //esi->evo->coop = NULL;
    //esi->evo->coop2 = NULL;
    //esi->evo->coopOrd = NULL;
    //esi->evo->coopBins = NULL;
    //esi->evo->coopPos = NULL;

    return esi;
}



// Prints entity names.
static void printNames( Evo * e )
{
    Pop pop = e->pop;

    SignalType   nrOfSignalTypes   = e->nrOfSignalTypes;
    SignalerType nrOfSignalerTypes = e->nrOfSignalerTypes;

    Pop nrOfSignalers = (pop - e->recSigDiff) / 2;
    //Pop nrOfReceivers = pop - nrOfSignalers;  // The ones left.
    assert2( ( (pop - e->recSigDiff) & 1 ) == 0 );

    Pop nrOfBaseSignalersForEachSignalType = nrOfSignalers / nrOfSignalTypes;
    Pop nrOfRemainderSignalers             = nrOfSignalers % nrOfSignalTypes;


    printf( "signalers: 0..%u\n", nrOfSignalers-1 );
    printf( "receivers: %u..%u\n", nrOfSignalers, pop-1 );


    // Go through all signaler classes.
    for ( SignalerType sT = 0; sT != nrOfSignalerTypes; sT++ )
    {
        // Print base signalers.
        printf( "signaler type %u: %u..%u", sT,
                sT     * nrOfBaseSignalersForEachSignalType,
                (sT+1) * nrOfBaseSignalersForEachSignalType - 1 );

        // Print remainder signalers.
        if ( sT >= nrOfSignalerTypes - nrOfRemainderSignalers )
        {
            printf( ", %u", nrOfSignalers - ( nrOfSignalerTypes - sT ) );
        }

        printf( "\n" );
    }
}



// Allocates evolution simulation arrays.
//   It's assumed that the wealth array holds the costs. wealth will be
// reallocated if needed.
//   Returns true iff there wasn't enough memory.
//   Also sets late settings, like printPeriod.
//   Also prints info.
bool sigSim_allocArrays( EvoSimInstance * esi )
{
    Evo * e = esi->evo;
    Wealth * w = e->wealth;
    Cost * * cost = NULL;
    Qual * * qual = NULL;
    Pop * aux = NULL;

    Wealth * wMax = NULL;
    Pop    * sMax = NULL;
    SignalType * sTMax = NULL;

    WealthAcc * wSum = NULL;
    Pop * signalCount = NULL;
    SignalType * sSort = NULL;

    //Coop * c = NULL;
    //Coop * c2 = NULL;
    //Coop coopMax = esi->settings->coopMaxAtStart;
    Pop popSize = e->pop;

    //Pop * cOrd = NULL;
    //Pop * cBins = NULL;
    //Pop * cPos = NULL;

    SignalType   nrOfSignalTypes   = e->nrOfSignalTypes;
    SignalerType nrOfSignalerTypes = e->nrOfSignalerTypes;

    Pop nrOfSignalers = (e->pop - e->recSigDiff) / 2;
    Pop nrOfReceivers = e->pop - nrOfSignalers;
    assert2( ( (e->pop - e->recSigDiff) & 1 ) == 0 );


    // Set late settings.

    // Set printPeriod.
    if ( esi->settings->printPeriod == UndefPrintPeriod )
    {
        esi->settings->printPeriod = e->nrOfRounds / DefaultPrintFrequency;
    }


    // Allocate arrays. They will be set up next.
    //w = malloc( sizeof(Wealth) * popSize );
    assert( w != NULL ); 
    cost = malloc( sizeof(Cost *) * nrOfSignalerTypes );
    qual = malloc( sizeof(Qual *) * popSize );
    aux  = malloc( sizeof(Pop)    * nrOfReceivers );

    wMax  = malloc( sizeof(Wealth)     * nrOfSignalerTypes );
    sMax  = malloc( sizeof(Pop)        * nrOfSignalerTypes );
    sTMax = malloc( sizeof(SignalType) * nrOfSignalerTypes );    

    wSum        = malloc( sizeof(WealthAcc)  * nrOfSignalTypes );
    signalCount = malloc( sizeof(Pop)        * nrOfSignalTypes );
    sSort       = malloc( sizeof(SignalType) * nrOfSignalTypes );
    
    //c = malloc( sizeof(Coop) * popSize );
    //c = malloc( sizeof(Coop) * nrOfProposers );
    //c2 = malloc( sizeof(Coop) * popSize );

    //cOrd = malloc( sizeof(Pop) * popSize );
    //cBins = malloc( sizeof(Pop) * 2*(Coop_Max+1) );
    //cPos = malloc( sizeof(Pop) * popSize );

    if ( cost == NULL  ||  qual == NULL  ||  aux == NULL    ||
         wMax == NULL  ||  sMax == NULL  ||  sTMax == NULL  ||
         wSum == NULL  ||  signalCount == NULL  ||  sSort == NULL )
    {
        return true;
    }

    
    // Allocate and initialize cost.
    for ( SignalerType s = 0; s != nrOfSignalerTypes; s++ )
    {
        cost[s] = malloc( sizeof(Cost) * nrOfSignalTypes );

        if ( cost[s] == NULL )
        {
            return true;
        }
    
        for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
        {
            cost[s][t] = 2000 - s*100 + t*20;  // ??
        }    
    }

    // If there are costs in wealth, copy them to cost.
    for ( SignalerType s = 0; s != nrOfSignalerTypes  &&
                              *w != UndefWealth; s++ )
    {
        for ( SignalType t = 0; t != nrOfSignalTypes  &&
                                *w != UndefWealth; t++ )
        {
            cost[s][t] = *w;
            w++;
        }    
    }


    // Allocate and initialize qual.
    {
        Qual startSpan = esi->settings->startSpan;
        Qual startQual = (Qual_Max/2 + Qual_Max%2 ) - startSpan/2; // min qual

        for ( Pop p = 0; p != popSize; p++ )
        {
            qual[p] = malloc( sizeof(Qual) * nrOfSignalTypes );

            if ( qual[p] == NULL )
            {
                return true;
            }
        
            for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
            {
                qual[p][t] = startQual + randomN(startSpan);
            }    
        }
    }


    // Initialize aux: all receivers will be placed in it, starting at 0.
    for (Pop a = 0; a != nrOfReceivers; a++)
    {
        aux[a] = a;
    }


    for ( SignalerType t = 0; t != nrOfSignalerTypes; t++ )
    {
        wMax[t]  = UndefWealth;
        sMax[t]  = UndefPop;
        sTMax[t] = SignalType_Max;
    }    


    // Set accumulation arrays.
    for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
    {
        wSum[t] = UndefWealthAcc;
        signalCount[t] = UndefPop;
        sSort[t] = t;  // Populate the array. Might be unsorted.
    }    


    // Handle wealth.
    if ( popSize != DefaultPop )
    {
        free(e->wealth);
        w = malloc( sizeof(Wealth) * popSize );

        if ( w == NULL )
        {
            return true;
        }
    }
    else
    {
        w = e->wealth;
    }

    // Initialize w.
    for (Pop a = 0; a != popSize; a++)
    {
        w[a] = 10;  // ? Not used.
    }


    // Set max wealth to guaranteed value, without resource.
    for ( SignalerType t = 0; t != nrOfSignalerTypes; t++ )
    {
        wMax[t] = Wealth_Min;

        // Go through all signals for the signaler.
        for ( SignalType s = 0; s != nrOfSignalTypes; s++ )
        {
            if ( -cost[t][s] > wMax[t] )
            {
                wMax[t] = -cost[t][s];
            }
        }
    }    


    // Set highQual.
    if ( e->highQual == UndefSignaler )
    {
        // The least difference between lowest costs for signaler types.
        Cost minDiff = Cost_Max;

        // Calculate min cost difference for signalers.
        for ( SignalerType s = 0; s != nrOfSignalerTypes; s++ )
        {
            Cost minCost = cost[s][0];  // The lowest cost.
            Cost sndMin = Cost_Max;     // The second lowest cost.

            // Find minCost and sndMin.
            for ( SignalType t = 1; t != nrOfSignalTypes; t++ )
            {
                if ( cost[s][t] < sndMin )
                {
                    if ( cost[s][t] < minCost )
                    {
                        sndMin = minCost;
                        minCost = cost[s][t];
                    }
                    else
                    {
                        sndMin = cost[s][t];
                    }
                }
            }    

            // Update minDiff.
            if ( sndMin-minCost <= minDiff )
            {
                minDiff = sndMin-minCost;
                e->highQual = s;
            }
        }
    }

    // Print the high quality type.
    if ( esi->settings->verbosityVector & EvoSimVerbosity_printHighQual )
    {
        printf( "high quality signaler type: %u\n", e->highQual );
    }

    if ( e->highQual >= nrOfSignalerTypes )
    {
        fprintf( stderr, "Error: high qual isn't a signaler type.\n" );

        return true;
    }


    e->wealth = w;
    e->cost = cost;
    e->qual = qual;
    e->aux = aux;
    e->wMax = wMax;
    e->sMax = sMax;
    e->sTMax = sTMax;
    e->wSum = wSum;
    e->signalCount = signalCount;
    e->sSort = sSort;

    //e->coop = c;
    //e->coop2 = c2;
    //e->coopOrd = cOrd;
    //e->coopBins = cBins;
    //e->coopPos = cPos;


    if ( esi->settings->verbosityVector & EvoSimVerbosity_printInfo )
    {
        //printCoopInfo(esi);
        //printCoop2Info(esi);
    }


    // Print entity names.
    if ( esi->settings->verbosityVector & EvoSimVerbosity_printNames )
    {
        printNames(e);
    }


    return false;
}



// Returns an appropriate population size.
Pop sigSim_appropriatePop( EvoSimInstance * esi )
{
    return max( DefaultPop - 0 * (esi->evo->nrOfRounds/100), 2 );  // ??
    // Keeping it to DefaultPop is good in that then the wealth array
    // isn't reallocated. Maybe change DefaultPop instead, if possible.
}



// Lets each signaler signal a receiver.
//   Also evolves or learns according to local results.
//   Also saves info about the gains.
static void signal( EvoSimInstance * esi )
{
    Settings * set = esi->settings;
    Evo      * e = esi->evo;

    Wealth * wealth = e->wealth;
    Cost * * cost = e->cost;
    Qual * * qual = e->qual;
    Pop * aux = e->aux;
    Wealth * wMax = e->wMax;
    Pop * sMax = e->sMax;
    SignalType * sTMax = e->sTMax;
    Pop pop = e->pop;

    SignalType   nrOfSignalTypes   = e->nrOfSignalTypes;
    SignalerType nrOfSignalerTypes = e->nrOfSignalerTypes;

    Pop nrOfSignalers = (pop - e->recSigDiff) / 2;
    Pop nrOfReceivers = pop - nrOfSignalers;  // The ones left.
    assert2( ( (pop - e->recSigDiff) & 1 ) == 0 );

    Pop nrOfBaseSignalersForEachSignalType = nrOfSignalers / nrOfSignalTypes;
    //Pop nrOfRemainderSignalers = nrOfSignalers % nrOfSignalTypes;


    double rSP = set->randomSignalProb;


    // Reset sMax and sTMax. Not used really.
    for ( SignalerType t = 0; t != nrOfSignalerTypes; t++ )
    {
        sMax[t]  = UndefPop;
        sTMax[t] = SignalType_Max;
    }    

 
    if Likely1( e->recSigDiff >= 0 )
    {
        // Go through all signalers, and randomly pick a non-picked receiver
        // for each signaler.

        SignalerType signalerType = 0;  // The type for s.
        bool doRemainderSignals = false;  // true iff the signaling is on the
                                          // last remainders.

        for ( Pop s = 0; s != nrOfSignalers; )
        {
            // Pick random aux position.
            Pop pos = randomN(nrOfReceivers);

            // r is the current receiver.
            Pop r = aux[pos];

            // Switch out r from current aux.
            nrOfReceivers--;
            aux[pos] = aux[nrOfReceivers];
            aux[nrOfReceivers] = r;


            // Pick signal, sig.
            SignalType sig = 0;

            // Probabilities greater than this are interpreted as true.
            double rd = RandomD();

            if Unlikely( rd <= rSP )
            {
                // Send a random signal.
                sig = randomN(nrOfSignalTypes);
            }
            else
            {
                // Sum qual weights.
                uint32_t sum = 0;
                for ( SignalType sg = 0; sg != nrOfSignalTypes; sg++ )
                {
                    sum += qual[s][sg];
                }

                // Pick randomly, based on qual.

                // Get the random signal.
                if Likely1( sum != 0 )
                {
                    uint32_t n = randomN(sum); 

                    for ( ; qual[s][sig] <= n; )
                    {
                        n -= qual[s][sig];
                        sig++;
                    }    
                }
                else
                {
                    // ?? This should never happen.
                    //   Regardless, sig == 0 would be fine here.
                }
            }

            assert( sig < nrOfSignalTypes );


            // Choose reply, based on qual.

            Pop rE = r + nrOfSignalers;  // r's entity position.
            bool affirm = false;  // r's response to sig.

            // Sum qual weights.
            uint32_t sum = 0;
            for ( SignalType sg = 0; sg != nrOfSignalTypes; sg++ )
            {
                sum += qual[rE][sg];
            }

            if Likely1( sum != 0 )
            {
                if ( randomN(sum) < qual[rE][sig] )
                {
                    affirm = true;
                }
            }
            else
            {
                // (??) Regardless, affirm == false would be fine here.
            }



            // Update qual according to results, focusing on the
            // quality of the signaler, and the answer.
            //   How to do this???? 
            //   You might want to do local learning regardless of any
            // global evolutionary pressure. This could be an option.

            // Update the signaler side.
            //   The weight is just raised or lowered.

            Cost gain = affirm * e->resource - cost[signalerType][sig];

            if ( set->evoPress & EvoPress_localSignalers )
            {
                if ( gain > wMax[signalerType] ) 
                {                                 
                    if ( qual[s][sig] != Qual_Max )
                    {
                        qual[s][sig]++;
                    }
                }
                else if ( gain < wMax[signalerType] )
                {
                    if ( qual[s][sig] != 0 )
                    {
                        qual[s][sig]--;
                    }
                }
            }

            //else
            // This will be done regardless.

            if ( gain > wMax[signalerType] )
          	{
                // Save signaler and signal. Might not be max. Not used.

                //wMax[signalerType] = gain;
                sMax[signalerType] = s;
                sTMax[signalerType] = sig;
            }

            wealth[s] = gain;

            // wealth isn't needed or used for the receivers.
            // The signal will be stored there instead. Hackish.
            // Maybe should be stored in some new space.
            // Only one (the first) for each signaler type needs
            // to be stored. That's very little extra memory.
            // Or not: it's useful to store all gains and signals 
            // for signalers.
            wealth[s+nrOfSignalers] = sig;


            // Update the receiver side.

            // Find out the quality of the signaler.
            bool sIsHighQual = signalerType == e->highQual;

            // Do the receivers get feedback also when they don't
            // affirm??? Maybe this can be an option.
            //   One might very well want to have some global 
            // evolutionary pressure too!!??

            // The weight is just raised or lowered.
            if ( set->evoPress & EvoPress_localReceivers )
            {
                if ( sIsHighQual )
                {
                	//if ( affirm )  // ?? Does one want this test?
                    {
                        if ( qual[rE][sig] != Qual_Max )
                        {
                            qual[rE][sig]++;
                        }
                    }
                }
                else
                {
                    if ( qual[rE][sig] != 0 )
                    {
                        qual[rE][sig]--;
                    }
                }
            }
            

            // Prepare for next iteration.

            s++;

            // Update signalerType for this new signaler.
            if ( s % nrOfBaseSignalersForEachSignalType == 0 )
            {
                assert( !doRemainderSignals );

                signalerType++;
                if Unlikely( signalerType == nrOfSignalerTypes )
                {
                    // Only the remainder signalers are left.
                    doRemainderSignals = true;
                    signalerType--;
                }
            }
            else if Unlikely( doRemainderSignals )
            {
                signalerType--;
                // The signalers are assumed to be evenly distributed over
                // the cost types except that the first signal types may
                // have one less signalers.
            }
        }
    }
    else // e->recSigDiff < 0
    {
        fprintf( stderr, "Error: receivers less than signalers isn't"
                         "supported yet.\n" );
        exit(EXIT_FAILURE);
    }
}



// Returns some 2-logarithm ceiling of v+1, minus 1 when v equals
// 2^k-1. gcc has some fast built-in function, but it shouldn't
// matter much which one is used.
#ifdef __GNUC__
#define log2C(v) ( (uint8_t)( sizeof(unsigned int) * 8 -     \
                              __builtin_clz( (v) + 1 ) -     \
                              ( ( ( (v) + 1 ) & (v) ) == 0 ) ) )
#else
static uint8_t log2C( Wealth v )
{
    uint8_t n = 0;

    for ( ; v != 0; v >>= 1 )
    {
        n++;
    }

    return n;
}
#endif


// Reduce or convert material wealth to a type of overall wealth.
//   Some diminishing returns reduction is used.
static void dimRet( EvoSimInstance * esi )
{
    //Settings * s = esi->settings;
    Evo * e = esi->evo;
    Pop nrOfSignalers = (e->pop - e->recSigDiff) / 2;
    Pop popSize = nrOfSignalers;
    Wealth * w = e->wealth;

    for ( Pop a = 0; a != popSize; a++ )
    {
        w[a] = 2*log2C(w[a]);  // ??
    }
}


// Reduce or convert material wealth to a type of overall wealth.
//   sqrt returns reduction is used.
static void sqrtRet( EvoSimInstance * esi )
{
    Evo * e = esi->evo;
    Pop nrOfSignalers = (e->pop - e->recSigDiff) / 2;
    Pop popSize = nrOfSignalers;
    Wealth * w = e->wealth;

    for ( Pop a = 0; a != popSize; a++ )
    {
        w[a] = round( sqrt(w[a]) );
    }
}


// Reduce or convert material wealth to a type of overall wealth.
//   cbrt returns reduction is used.
static void cbrtRet( EvoSimInstance * esi )
{
    Evo * e = esi->evo;
    Pop nrOfSignalers = (e->pop - e->recSigDiff) / 2;
    Pop popSize = nrOfSignalers;
    Wealth * w = e->wealth;

    for ( Pop a = 0; a != popSize; a++ )
    {
        w[a] = round( cbrt(w[a]) );
    }
}


// Reduce or convert material wealth to a type of overall wealth.
//   esi->settings->returns-th root returns reduction is used.
static void rootRet( EvoSimInstance * esi )
{
    Evo * e = esi->evo;
    Pop nrOfSignalers = (e->pop - e->recSigDiff) / 2;
    Pop popSize = nrOfSignalers;
    Wealth * w = e->wealth;
    double r = 1.0 / esi->settings->returns;

    for ( Pop a = 0; a != popSize; a++ )
    {
        w[a] = round( pow( w[a], r ) );  // The rth root of w[a].
    }
}


static void returns( EvoSimInstance * esi )
{
    uint32_t r = esi->settings->returns;

    switch (r)
    {
    case 0:
        dimRet(esi);
        break;

    case 1:
        break;

    case 2:
        sqrtRet(esi);
        break;

    case 3:
        cbrtRet(esi);
        break;

    default:
        rootRet(esi);
        break;
    }
}



// Evolve signalers.
static void evolveSignalers( EvoSimInstance * esi )
{
    Evo * e = esi->evo;

    Wealth * wealth = e->wealth;
    //Cost * * cost = e->cost;
    Qual * * qual = e->qual;
    //Pop * aux = e->aux;
    //Wealth * wMax = e->wMax;
    //Pop * sMax = e->sMax;
    //SignalType * sTMax = e->sTMax;
    WealthAcc * wSum = e->wSum;
    Pop * signalCount = e->signalCount;
    //SignalType * sSort = e->sSort;
    
    Pop pop = e->pop;

    SignalType   nrOfSignalTypes   = e->nrOfSignalTypes;
    SignalerType nrOfSignalerTypes = e->nrOfSignalerTypes;

    Pop nrOfSignalers = (pop - e->recSigDiff) / 2;
    //Pop nrOfReceivers = pop - nrOfSignalers;
    assert2( ( (pop - e->recSigDiff) & 1 ) == 0 );

    Pop nrOfBaseSignalersForEachSignalType = nrOfSignalers / nrOfSignalTypes;
    Pop nrOfRemainderSignalers             = nrOfSignalers % nrOfSignalTypes;


    if ( Unlikely( e->recSigDiff < 0 ) )
    {
        fprintf( stderr, "Error: receivers less than signalers isn't"
                         "supported yet.\n" );
        exit(EXIT_FAILURE);
    }


    // Go through all signaler classes.
    for ( SignalerType sT = 0; sT != nrOfSignalerTypes; sT++ )
    {
        //Wealth wMx = wMax[sT];
        //Pop sMx = sMax[sT];  // Might be undefined!
        // sMx is of type sT, if defined.
        //assert( sMx == UndefPop  ||
        //        sT*nrOfBaseSignalersForEachSignalType <= sMx );
        //assert( sMx == UndefPop  ||
        //        sMx < (sT+1) * nrOfBaseSignalersForEachSignalType  ||
        //        //( nrOfRemainderSignalers > 0 )  &&
        //        ( sT >= nrOfSignalerTypes - nrOfRemainderSignalers )  &&
        //        ( sMx == nrOfSignalers - ( nrOfSignalerTypes - sT ) ) );
        //SignalType sTMx = sTMax[sT];


        // Reset accumulation arrays for this signaler class.
        for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
        {
            wSum[t] = 0;
            signalCount[t] = 0;
        }    


        // Go through all signalers in sT, including any remainder.

        // Calculate average result for each signal.

        for ( Pop s         =  sT    * nrOfBaseSignalersForEachSignalType, 
                  sTBaseEnd = (sT+1) * nrOfBaseSignalersForEachSignalType;
              s != sTBaseEnd; s++ )
        {
            wSum[ wealth[s+nrOfSignalers] ] += wealth[s];
            signalCount[ wealth[s+nrOfSignalers] ]++;
        }

        // Handle any remainder signaler with the sT type.
        if ( sT >= nrOfSignalerTypes - nrOfRemainderSignalers )
        {
            Pop s = nrOfSignalers - ( nrOfSignalerTypes - sT );

            wSum[ wealth[s+nrOfSignalers] ] += wealth[s];
            signalCount[ wealth[s+nrOfSignalers] ]++;
        }


        // Find best signal.
        SignalType bestSignal = 0;
        for ( SignalType s = 1; s != nrOfSignalTypes; s++ )
        {
            if ( (double)wSum[s] / signalCount[s]  >
                 (double)wSum[bestSignal] / signalCount[bestSignal] )
            {
                bestSignal = s;
            }
        }


        // Update weights.

        // Go through all signalers in sT, including any remainder.

        for ( Pop s         =  sT    * nrOfBaseSignalersForEachSignalType, 
                  sTBaseEnd = (sT+1) * nrOfBaseSignalersForEachSignalType;
              s != sTBaseEnd; s++ )
        {
            for ( SignalType sig = 0; sig != nrOfSignalTypes; sig++ )
            {
                if ( sig == bestSignal )
                {
                    if ( qual[s][sig] != Qual_Max )
                    {
                        qual[s][sig]++;
                    }
                }
                else
                {
                    if ( qual[s][sig] != 0 )
                    {
                        qual[s][sig]--;
                    }
                }
            }
        }


        // Handle any remainder signaler with the sT type.
        if ( sT >= nrOfSignalerTypes - nrOfRemainderSignalers )
        {
            Pop s = nrOfSignalers - ( nrOfSignalerTypes - sT );

            for ( SignalType sig = 0; sig != nrOfSignalTypes; sig++ )
            {
                if ( sig == bestSignal )
                {
                    if ( qual[s][sig] != Qual_Max )
                    {
                        qual[s][sig]++;
                    }
                }
                else
                {
                    if ( qual[s][sig] != 0 )
                    {
                        qual[s][sig]--;
                    }
                }
            }
        }    
    }
}



// Evolve receivers.
static void evolveReceivers( EvoSimInstance * esi )
{
    Evo * e = esi->evo;
    Settings * set = esi->settings;

    //Wealth * wealth = e->wealth;
    //Cost * * cost = e->cost;
    Qual * * qual = e->qual;
    //Pop * aux = e->aux;
    //Wealth * wMax = e->wMax;
    //Pop * sMax = e->sMax;
    //SignalType * sTMax = e->sTMax;
    WealthAcc * wSum = e->wSum;
    Pop * signalCount = e->signalCount;
    //SignalType * sSort = e->sSort;
    
    Pop pop = e->pop;

    SignalType   nrOfSignalTypes   = e->nrOfSignalTypes;
    SignalerType nrOfSignalerTypes = e->nrOfSignalerTypes;

    Pop nrOfSignalers = (pop - e->recSigDiff) / 2;
    //Pop nrOfReceivers = pop - nrOfSignalers;
    assert2( ( (pop - e->recSigDiff) & 1 ) == 0 );

    Pop nrOfBaseSignalersForEachSignalType = nrOfSignalers / nrOfSignalTypes;
    Pop nrOfRemainderSignalers             = nrOfSignalers % nrOfSignalTypes;


    // Calculate averages, for each signaler type.

    for ( SignalerType sT = 0; sT != nrOfSignalerTypes; sT++ )
    {
        // Skip iterations depending on settings.

        if ( sT != e->highQual  &&  !( set->evoPress & EvoPress_globalRecLow ) )
        {
            continue;
        }

        if ( sT == e->highQual  &&  !( set->evoPress & EvoPress_globalRecHigh ) )
        {
            continue;
        }


        // Reset accumulation arrays for this signaler class.
        for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
        {
            wSum[t] = 0;
            signalCount[t] = 0;
        }    


        // Go through all signalers in sT, including any remainder.

        // Calculate average weights for each signal.

        for ( Pop s         =  sT    * nrOfBaseSignalersForEachSignalType, 
                  sTBaseEnd = (sT+1) * nrOfBaseSignalersForEachSignalType;
              s != sTBaseEnd; s++ )
        {
            for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
            {
                wSum[t] += qual[s][t];
            }    
        }

        // Handle any remainder signaler with the sT type.
        if ( sT >= nrOfSignalerTypes - nrOfRemainderSignalers )
        {
            Pop s = nrOfSignalers - ( nrOfSignalerTypes - sT );

            for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
            {
                wSum[t] += qual[s][t];
            }    
        }


        // Find sT's signal with highest weight.

        SignalType heaviestSignal = 0;

        for ( SignalType s = 1; s != nrOfSignalTypes; s++ )
        {
            if ( wSum[s] > wSum[heaviestSignal] )
            {
                heaviestSignal = s;
            }
        }


        // Evolve receivers.

        if ( sT == e->highQual )
        {
            for ( Pop p = nrOfSignalers; p != pop; p++ )
            {
                for ( SignalType sig = 0; sig != nrOfSignalTypes; sig++ )
                {
                    if ( sig == heaviestSignal )
                    {
                        if ( qual[p][sig] != Qual_Max )
                        {
                            qual[p][sig]++;
                        }
                    }
                    else
                    {
                        if ( qual[p][sig] != 0 )
                        {
                            qual[p][sig]--;
                        }
                    }
                }
            }
        }
        else
        {
            for ( Pop p = nrOfSignalers; p != pop; p++ )
            {
                for ( SignalType sig = 0; sig != nrOfSignalTypes; sig++ )
                {
                    if ( sig == heaviestSignal )
                    {
                        if ( qual[p][sig] != 0 )
                        {
                            qual[p][sig]--;
                        }
                    }
                    else if ( set->evoPress & EvoPress_globalRecLowExclMid )
                    {
                        if ( qual[p][sig] != Qual_Max )
                        {
                            qual[p][sig]++;
                        }
                    }
                }
            }
        }
    }
}



static void evolve( EvoSimInstance * esi )
{
    Settings * set = esi->settings;

    // Update signaler side.
    if ( set->evoPress & EvoPress_globalSignalers )
    {
        evolveSignalers(esi);
    }

    // Update receiver side.
    if ( ( set->evoPress & EvoPress_globalRecHigh )  ||
         ( set->evoPress & EvoPress_globalRecLow  ) )
    {
        evolveReceivers(esi);        
    }
}



// Calculates and prints average weights for the receivers.
static void printAvgRecWeights( Evo * e )
{
    Qual * * qual = e->qual;
    WealthAcc * wSum = e->wSum;  // To hold the weight sums.

    Pop pop = e->pop;

    SignalType nrOfSignalTypes = e->nrOfSignalTypes;

    Pop nrOfSignalers = (pop - e->recSigDiff) / 2;
    Pop nrOfReceivers = e->pop - nrOfSignalers;


    // Reset accumulation array.
    for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
    {
        wSum[t] = 0;
    }    


    // Calculate weight sums.
    for ( Pop p = nrOfSignalers; p != pop; p++ )
    {
        for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
        {
            wSum[t] += qual[p][t];
        }    
    }


    // Print averages.

    printf( "weight averages for receivers: " );

    for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
    {
        printf( "%.3f ", ( (double)wSum[t] / (double)nrOfReceivers )  /
                         (double)Qual_Max );
    }    


    printf( "\n" );
}



// Prints e->qual, normalized.
static void dumpQual( Evo * e )
{
    Qual * * qual = e->qual;

    Pop pop = e->pop;
    SignalType nrOfSignalTypes = e->nrOfSignalTypes;


    fprintf( stdout, "learned weights: " );


    for ( Pop p = 0; p != pop; p++ )
    {
        fprintf( stdout, "%llu: ", (long long unsigned)p );
        for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
        {
            fprintf( stdout, "%.3g ",
                     (double)qual[p][t] / (double)Qual_Max );
        }    
    }


    fprintf( stdout, "\n" );
}



// Returns true iff the weights of w and q are equal.
//   q's weights close to 0 and 1 will be rounded iff rndEnds is true.
static bool areEqual( Pop * w, Qual * q, SignalType nrOfSignals, bool rndEnds )
{
    for ( SignalType s = 0; s!= nrOfSignals; s++ )
    {
        if ( w[s] != q[s] )
        {
            if ( rndEnds )
            {
                if ( q[s] == 1 )
                {
                    if ( w[s] != 0 )
                    {
                        return false;
                    }
                }
                else if ( q[s] == Qual_Max-1 )
                {
                    if ( w[s] != Qual_Max )
                    {
                        return false;
                    }
                }
                else
                {
                    return false;
                }
            }
            else
            {
                return false;
            }
        }
    }

    return true;
}



// Prints qual, in a clearer way, with consecutive entities with the
// same weights skipped iff skip is true.
//   Weights very close to 0 or 1 are rounded to 0 and 1 iff
// roundEndWeights is true and skip is true.
static void printQual( Evo * e, bool skip, bool roundEndWeights )
{
    Qual * * qual = e->qual;

    Pop pop = e->pop;

    SignalType   nrOfSignalTypes   = e->nrOfSignalTypes;
    SignalerType nrOfSignalerTypes = e->nrOfSignalerTypes;

    Pop nrOfSignalers = (pop - e->recSigDiff) / 2;
    //Pop nrOfReceivers = pop - nrOfSignalers;  // The ones left.
    assert2( ( (pop - e->recSigDiff) & 1 ) == 0 );

    Pop nrOfBaseSignalersForEachSignalType = nrOfSignalers / nrOfSignalTypes;
    Pop nrOfRemainderSignalers             = nrOfSignalers % nrOfSignalTypes;


    // A temporary array for the dup weights.
    Pop * w = e->signalCount;


    printf( "learned weights:\n" );


    // Print signalers.

    printf( "signalers: 0..%u:\n", nrOfSignalers-1 );

    // Go through all signaler classes.
    for ( SignalerType sT = 0; sT != nrOfSignalerTypes; sT++ )
    {
        // Print base signalers.
        printf( "signaler type %u: %u..%u", sT,
                sT     * nrOfBaseSignalersForEachSignalType,
                (sT+1) * nrOfBaseSignalersForEachSignalType - 1 );

        // Print remainder signaler.
        if ( sT >= nrOfSignalerTypes - nrOfRemainderSignalers )
        {
            printf( ", %u", nrOfSignalers - ( nrOfSignalerTypes - sT ) );
        }

        printf( ":\n" );


        // Print qual for sT.
        if ( !skip )
        {
            for ( Pop s         =  sT    * nrOfBaseSignalersForEachSignalType, 
                      sTBaseEnd = (sT+1) * nrOfBaseSignalersForEachSignalType;
                  s != sTBaseEnd; s++ )
            {
                printf( "%llu: ", (long long unsigned)s );

                for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
                {
                    printf( "%.3g ", (double)qual[s][t] / (double)Qual_Max );
                }    
            }
        }
        else
        {
            // Print qual for sT smartly, skipping equal weights parts.
            for ( Pop s         =  sT    * nrOfBaseSignalersForEachSignalType, 
                      sTBaseEnd = (sT+1) * nrOfBaseSignalersForEachSignalType;
                  s != sTBaseEnd; )
            {
                // Handle first entity in the duplicate row.

                // Number of entities with weights equaling the current one.
	            Pop dups = 0;
	        
                printf( "%llu: ", (long long unsigned)s );

                for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
                {
                    if ( roundEndWeights )
                    {
                        Qual wst = qual[s][t];

                        if ( wst == 1 )
                        {
                            w[t] = 0;
                        }
                        else if ( wst == Qual_Max-1 )
                        {
                            w[t] = Qual_Max;
                        }
                        else
                        {
                            w[t] = wst;
                        }
                    }
                    else
                    {
                        w[t] = qual[s][t];
                    }

                    printf( "%.3g ", (double)w[t] / (double)Qual_Max );
                }    
            
                // Skip entities with the same weight as the above first one.
                for ( s++; s != sTBaseEnd  &&
                           areEqual( w, qual[s], nrOfSignalTypes,
                                     roundEndWeights ); s++ )
                {
                    dups++;            
                }    

                if ( dups > 0 )
                {
                    printf( "... %llu: ", (long long unsigned)(s-1) );

                    for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
                    {
                        printf( "%.3g ", (double)w[t] / (double)Qual_Max );

                        //assert( w[t] == qual[s-1][t] );  // not if rounded
                    }    
                }
            }
        }


        // Handle any remainder signaler with the sT type.
        if ( sT >= nrOfSignalerTypes - nrOfRemainderSignalers )
        {
            Pop s = nrOfSignalers - ( nrOfSignalerTypes - sT );

            printf( "%llu: ", (long long unsigned)s );

            for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
            {
                printf( "%.3g ", (double)qual[s][t] / (double)Qual_Max );
            }    
        }

        printf( "\n" );
    }


    // Print receivers.

    printf( "receivers: %u..%u:\n", nrOfSignalers, pop-1 );

    if ( !skip )
    {
        for ( Pop p = nrOfSignalers; p != pop; p++ )
        {
            printf( "%llu: ", (long long unsigned)p );

            for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
            {
                printf( "%.3g ", (double)qual[p][t] / (double)Qual_Max );
            }    
        }
    }
    else
    {
        for ( Pop p = nrOfSignalers; p != pop; )
        {
            // Handle first entity in the duplicate row.

             // Number of entities with weights equaling the current one.
            Pop dups = 0;
	        
            printf( "%llu: ", (long long unsigned)p );

            for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
            {
                if ( roundEndWeights )
                {
                    Qual wst = qual[p][t];

                    if ( wst == 1 )
                    {
                        w[t] = 0;
                    }
                    else if ( wst == Qual_Max-1 )
                    {
                        w[t] = Qual_Max;
                    }
                    else
                    {
                        w[t] = wst;
                    }
                }
                else
                {
                    w[t] = qual[p][t];
                }

                printf( "%.3g ", (double)w[t] / (double)Qual_Max );
            }    
            
            // Skip entities with the same weight as the above first one.
            for ( p++; p != pop  &&  areEqual( w, qual[p], nrOfSignalTypes,
                                               roundEndWeights ); p++ )
            {
                dups++;            
            }    

            if ( dups > 0 )
            {
                printf( "... %llu: ", (long long unsigned)(p-1) );

                for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
                {
                    printf( "%.3g ", (double)w[t] / (double)Qual_Max );

                    //assert( w[t] == qual[p-1][t] );  // not if rounded
                }    
            }
        }
    }

    printf( "\n" );


    printAvgRecWeights(e);
}



static void printWeights( EvoSimInstance * esi )
{
    Evo * e = esi->evo;
    Settings * s = esi->settings;

    switch ( s->weightPresentation )
    {
    case 0:

        break;
    
    case 1:

        dumpQual(e);

        break;

    case 2:

        printQual( e, false, false );

        break;

    case 3:

        printQual( e, true, false );

        break;

    case 4:  // fall-through
    default:

        printQual( e, true, true );

        break;
    }
}



static void printSimResult( EvoSimInstance * esi )
{
    //Evo * e = esi->evo;
    //Settings * s = esi->settings;

    printWeights(esi);
}



// Simulates signal evolution.
//   Returns true iff there wasn't enough memory.
//   One round takes linear time in the number of entities.
bool sigSim_sim( EvoSimInstance * esi )
{
    //Evo * evo = esi->evo;
    Round nrOfRounds = esi->evo->nrOfRounds;

    for ( Round r = 0; r != nrOfRounds; r++ )
    {
        //assert4( ordCheck(esi->evo) );
        //assert4( rangeCheck(esi) );


        // Produce signals.
        signal(esi);


        // Reduce or convert material wealth to a type of overall wealth.
        returns(esi);


        // Evolve.
        evolve(esi);


        if ( ( esi->settings->verbosityVector &
               EvoSimVerbosity_printInfo )  &&
             ( r % esi->settings->printPeriod == 0 ) )
        {
            fprintf( stdout, "after round %llu:\n",
                     (unsigned long long)r );

            printWeights(esi);

            //assert3( rangeCheck(esi) );
        }
    }


    // Print result.
    if ( esi->settings->verbosityVector & EvoSimVerbosity_printResult )
    {
        printSimResult(esi);
    }


    return false;
}
