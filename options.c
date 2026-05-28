// Module for handling command line options.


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


#include "options.h"
#include "common.h"
#include "sigSim.h"

// To do: Switch from getopt to Argp?
#ifndef NoGetopt
#include <getopt.h>
#endif

#include <stdbool.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <ctype.h>


#ifndef sigSimVersion
#define sigSimVersion "<no version number available>"
#endif



// Prints the --help message.
static void printHelpMessage( EvoSimInstance * esi )
{
    Settings * s = esi->settings;
    Evo      * e = esi->evo;

    fprintf(
stdout,
"\nUsage: signalSim [options] [<nrOfRounds>]\n"
"signalSim simulates signaling evolution, "
"following and generalizing\n"
"\"Condition-dependent trade-offs maintain honest signalling\"\n"
"by Szabolcs Szamado, Flora Samu, and Karoly Takacs.\n"
           );

    fprintf(
stdout,
"\nOptions, with defaults in [ ]:\n"
"For more on what the options mean, see sigSim.h.\n"
           );

    fprintf(
stdout,
"  -h --help               Print this message.\n"
           );

    fprintf(
stdout,
//"  -c --coop-max-at-start <unsigned integer>\n"
"  -c --cost <integers separated by comma, with no space>\n"
"                          Set costs, [signaler-types][signal-types].\n"
"                          E.g. \"-c 0,20,-10,-5\", where 20 is the\n"
"                          cost of the first signaler type on the second\n"
"                          signal type. A last comma is optional.\n"
           );

    fprintf(
stdout,
"  -d --rec-sig-diff <integer>\n"
"                          Set recSigDiff value.\n"
"                          pop = receivers + signalers.\n"
"                          receivers - signalers = recSigDiff.\n"
"                          recSigDiff takes precedence over population:\n"
"                          1 will be added to pop size iff pop and\n"
"                          recSigDiff aren't both odd or even.\n"
"                          Meant to be non-negative. A negative value\n"
"                          might not be supported. [%d]\n"
//"  -e --change-prob <float>\n"
//"                          The probability that entities not gaining the\n"
//"                          most for a round will change (likely in the\n"
//"                          most promising direction). Not used. [%g]\n"
"  -E --evo-press [unsigned integer]\n"
"                          Set pressure vector. 0b1 means that signalers\n"
"                          will learn locally, 0b10 globally. 0b100 means\n"
"                          that receivers will learn locally, 0b1000\n"
"                          globally from high quality signalers, 0b10000\n"
"                          globally from low quality signalers.\n"
"                          0b100000 means that excluded middle holds for\n"
"                          global low quality learning for receivers.\n"
"                          No argument means that the old value\n"
"                          will be ORed with 0b111110. [%#llx]\n"
"                          The integer can be bin (0b), hex (0x),\n"
"                          octal (0), or plain decimal.\n"
"  -g --random-signal-prob <float>\n"
"                          The probability that signalers will send a random\n"
"                          signal. [%g]\n"
"  -p --pop <unsigned integer>\n"
"                          Set the population size. [%u]\n"
"  --print-sim[=no|yes]    Print simulation if possible. [%s]\n"
"  --print-options         Print option settings and then quit.\n"
"                             To fine-tune the verbosity, run e.g.\n"
"                          './signalSim -v3 --print-options'\n"
"                          and then tune the printed verbosity vector.\n"
"  -P --print-weights-every-n-rounds <unsigned integer>\n"
"                          Set the print frequency. [r/%u]\n"
"  -q --quiet --silent     Run silently; only print error messages.\n"
"  -Q --high-qual          Set the high quality signaler. [(last) min diff]\n"
"                          The default is the type with the least cost\n"
"                          difference, with a later signaler type being of\n"
"                          higher quality if the differences are equal.\n"
"  -r --nr-of-rounds <unsigned integer>\n"
"                          Set the number of rounds to be simulated. [%llu]\n",
(signed int)e->recSigDiff,
//(double)s->changeProb,
(unsigned long long int)s->evoPress,
(double)s->randomSignalProb,
(unsigned int)e->pop,
(s->verbosityVector & EvoSimVerbosity_printSim) ? "yes" : "no",
//(unsigned int)s->printPeriod,
DefaultPrintFrequency,
(unsigned long long int)e->nrOfRounds
           );

    fprintf(
stdout,
"  -R --returns [integer]  Set material returns. 1 is the default and \n"
"                          means linear returns.\n"
"                          0 means diminishing or logarithmic returns.\n"
"                            0 means log. 1 means linear. 2 means square\n"
"                          root. 3 means cube root. n means nth root. [%u]\n",
//"  -b --coop-bound <float>\n"
//"                          Set how bound to coop2 coop should be.\n"
//"                          coopBound*coop[a] >= coop2[a]. [%g]\n",
(unsigned int)s->returns
//(double)s->coopBound
           );

    fprintf(
stdout,
"  -s --seed <seed>        Set the seed. [current time]\n"
           );

    fprintf(
stdout,

"  -S --nr-of-signal-types <unsigned integer>\n"
"                          Set the number of signal types. [%llu]\n"
//"  -t --coop-signal <unsigned integer>\n"
//"                          Set the effort spent to break ties.\n"
//"                            0 means no effort. 1 means a bit. 2 a bit\n"
//"                          more... Not used. [%u]\n"
"  -T --nr-of-signaler-types <unsigned integer>\n"
"                          Set the number of signaler types. [%llu]\n"
"  -v --verbose [level]    Set verbosity level (0-9). No arg means 8. [4]\n"
"  --verbosity-vector <unsigned integer>\n"
"                          Set the verbosity vector. [%#llx]\n"
"                          The integer can be bin (0b), hex (0x),\n"
"                          octal (0), or plain decimal.\n"
"  --version               Print the version number.\n"
"  -V --resource-value <integer>\n"
"                          Set the value of the resource that receivers\n"
"                          have. [%d]\n"
"  -w --start-span <unsigned int >= 1>\n"
"                          Set the starting weight window size. [%u]\n"
"  -W --weight-presentation <unsigned integer>\n"
"                          Set how to print weights. 0 means no printing.\n"
"                          1 means memory dump. 2 means memory dump with\n"
"                          entity types separated. 3 means that consecutive\n"
"                          entities with the same weights are skipped.\n"
"                          4 means the same as 3 but with weights very\n"
"                          close to 0 or 1 rounded. [%u]\n",
(unsigned long long int)e->nrOfSignalTypes,
//(unsigned int)s->coopSignal,
(unsigned long long int)e->nrOfSignalerTypes,
(unsigned long long int)s->verbosityVector,
(signed int)e->resource,
(unsigned int)s->startSpan,
(unsigned int)s->weightPresentation
           );

    fprintf(
stdout,
"\nFor more on what the options mean, see sigSim.h.\n"
           );

    fprintf(
stdout,
"\nsignalSim is open source licensed under the Reciprocal Public\n"
"License, version 1.1; Copyright (C) 2023 Daniel Vallstrom.\n"
           );

    fprintf(
stdout,
"\nSend bug reports, feedback, etc. to daniel.vallstrom@gmail.com.\n\n"
           );
}



// Sets the verbosity level.
static void setVerbosityLevel( EvoSimInstance * esi, unsigned int vl )
{
    EvoSimVerbosityVector vv = 0;

    switch ( vl )
    {

    // All cases are fall-throughs:

    default:

    case 9: case 8:
        vv |= EvoSimVerbosity_asciiPrintSim;
    case 7:
        vv |= EvoSimVerbosity_printInfo;
    case 6:
        vv |= EvoSimVerbosity_printTime;
    case 5:
        vv |= EvoSimVerbosity_printSim;
    case 4:
        vv |= EvoSimVerbosity_printHighQual;
        vv |= EvoSimVerbosity_printNames;
        vv |= EvoSimVerbosity_printSeed;
    case 3:
        vv |= EvoSimVerbosity_printResult;
    case 2:
    case 1:
        vv |= EvoSimVerbosity_printErrors;
    case 0:

        break;
    }

    esi->settings->verbosityVector = vv;
}


// Prints all costs in e->wealth, separated by comma, with no space.
static void printWCost( Evo * e )
{
    Wealth * w = e->wealth;

    //SignalType   nrOfSignalTypes   = e->nrOfSignalTypes;
    //SignalerType nrOfSignalerTypes = e->nrOfSignalerTypes;


    while ( *w != UndefWealth )
    {
        printf( "%lld", (long long int) *w );
        putc( ',', stdout );  // A last comma is fine.
        w++;
    }
}



// Prints option settings.
static void printSettings( EvoSimInstance * esi )
{
    Settings * s = esi->settings;
    Evo      * e = esi->evo;

    printf(
//"  --coop-max-at-start=%u"
"  --rec-sig-diff=%d"
//"  --change-prob=%g"
"  --random-signal-prob=%g"
//"  --coop-bound=%g"
"  --print-weights-every-n-rounds=%u"
"  --pop=%u"
"  --nr-of-rounds=%llu"
"  --print-sim=%s",
//(unsigned int)s->coopMaxAtStart,
(signed int)e->recSigDiff,
//(double)s->changeProb,
(double)s->randomSignalProb,
//(double)s->coopBound,
(unsigned int)s->printPeriod,
(unsigned int)e->pop,
(unsigned long long int)e->nrOfRounds,
(s->verbosityVector & EvoSimVerbosity_printSim) ? "yes" : "no"
          );

    printf(
"  --nr-of-signal-types=%llu"
"  --nr-of-signaler-types=%llu"
"  --verbosity-vector=%#llx"
"  --resource-value=%d"
"  --start-span=%u"
"  --evo-press=%#llx"
"  --weight-presentation=%u",
//"  --coop-signal=%u",
(unsigned long long int)e->nrOfSignalTypes,
(unsigned long long int)e->nrOfSignalerTypes,
(unsigned long long int) s->verbosityVector,
(signed int)e->resource,
(unsigned int)s->startSpan,
(unsigned long long int)s->evoPress,
(unsigned int)s->weightPresentation
//(unsigned int)s->coopSignal
          );

    printf( "  --cost=" );
    printWCost(e);

    putc( '\n', stdout );
}



#if 0
// Reads a cost array.
//   Puts costs in e->cost.
//   Returns true iff something went wrong.
static bool read2DIntArray( char * s, Evo * e )
{
    Cost * * cost = e->cost;

    SignalType   nrOfSignalTypes   = e->nrOfSignalTypes;
    SignalerType nrOfSignalerTypes = e->nrOfSignalerTypes;


    // Check if s is NULL.
    if ( s == NULL  &&  nrOfSignalerTypes != 0  &&
                        nrOfSignalTypes   != 0  )
    {
        return true;
    }


    for ( SignalerType sT = 0; sT != nrOfSignalerTypes; sT++ )
    {
        for ( SignalType t = 0; t != nrOfSignalTypes; t++ )
        {
            // Read cost.

            // Contains the accumulated number.
            long long int k;

            // Holds the sign of the number.
            long long int negSign;

            if ( *s == '-' )
            {
                negSign = -1;
                s++;
            }
            else
            {
                negSign = 1;
            }

            if ( !isdigit(*s) )
            {
                return true;
            }
   
            k = *s - '0';
            s++;
            while ( isdigit(*s) )
            {
                k = 10 * k + ( *s - '0' );
                s++;
            }

            cost[sT][t] = negSign * k;  // Check bounds!!??


            // Handle comma.
            if ( *s == ',' )
            {
                s++;
            }
            else if ( *s != '\0' )
            {
                return true;
            }	 
        }
    }


    if ( *s != '\0' )
    {
        return true;
    }


    return false;
}
#endif



// Reads costs.
//   Puts them in evo->wealth. The place after the last one is marked with
// UndefWealth.
//   Costs can be at most DefaultPop-1 many.
//   Returns true iff something went wrong.
static bool readCost( char * s, Evo * e )
{
    Wealth * w = e->wealth;
    assert( w != NULL );

    uint32_t nrOfCosts = 0;

    //SignalType   nrOfSignalTypes   = e->nrOfSignalTypes;
    //SignalerType nrOfSignalerTypes = e->nrOfSignalerTypes;


    // Check if s is NULL.
    if ( s == NULL )
    {
        return true;
    }


    while ( *s != '\0' )
    {
        // Read cost.

        // Contains the accumulated number.
        long long int k;

        // Holds the sign of the number.
        long long int negSign;

        if ( *s == '-' )
        {
            negSign = -1;
            s++;
        }
        else
        {
            negSign = 1;
        }

        if ( !isdigit(*s) )
        {
            return true;
        }
   
        k = *s - '0';
        s++;
        while ( isdigit(*s) )
        {
            k = 10 * k + ( *s - '0' );
            s++;
        }

        if ( nrOfCosts == DefaultPop )
        {
            return true;
        }

        // Check bounds.
        if ( negSign*k < Wealth_Min  ||  negSign*k >= Wealth_Max )
        {
            return true;
        }

        w[nrOfCosts] = negSign * k;
        nrOfCosts++;

        // Handle comma.
        if ( *s == ',' )
        {
            s++;
        }
        else if ( *s != '\0' )
        {
            return true;
        }	 
    }


    // Save nrOfCosts.
    if ( nrOfCosts == DefaultPop )
    {
        return true;
    }
    w[nrOfCosts] = UndefWealth;


    return false;
}



// Parse the command line options.
//   Returns 0 iff everything went fine and you should continue on.
// Returns 1 iff there was an error. Returns > 1 for e.g. --help and you
// should stop.
//   If the population size isn't set, then it will be set to an appropriate
// value.
static int parseCommandLineOptions( EvoSimInstance * esi,
                                    int argC, char * * argV )
{
    #ifndef NoGetopt

    // Tells whether or not the number of rounds has been specified.
    bool nrOfRoundsIsSet = false;

    // Tells whether or not the population size has been specified.
    bool popIsSet = false;

    {
        int c;

        int optionIndex;   // Never used.

        static struct option longOptions[] =
        {
            { "evo-press",              optional_argument, NULL, 'E' },
            { "print-weights-every-n-rounds",
                                        required_argument, NULL, 'P' },
            { "high-qual",              required_argument, NULL, 'Q' },
            { "returns",                optional_argument, NULL, 'R' },
            { "nr-of-signal-types",     required_argument, NULL, 'S' },
            { "nr-of-signaler-types",   required_argument, NULL, 'T' },
            { "resource-value",         required_argument, NULL, 'V' },
            { "weight-presentation",    required_argument, NULL, 'W' },
            //{ "coop-bound",             required_argument, NULL, 'b' },
            //{ "coop-max-at-start",      required_argument, NULL, 'c' },
            { "costs",                  required_argument, NULL, 'c' },
            { "rec-sig-diff",           required_argument, NULL, 'd' },
            { "change-prob",            required_argument, NULL, 'e' },
            { "random-signal-prob",     required_argument, NULL, 'g' },
            { "help",                   no_argument,       NULL, 'h' },
            { "pop",                    required_argument, NULL, 'p' },
            { "quiet",                  no_argument,       NULL, 'q' },
            { "silent",                 no_argument,       NULL, 'q' },
            { "nr-of-rounds",           required_argument, NULL, 'r' },
            { "seed",                   required_argument, NULL, 's' },
            { "coop-signal",            required_argument, NULL, 't' },
            { "verbose",                optional_argument, NULL, 'v' },
            { "start-span",             required_argument, NULL, 'w' },
            { "version",                no_argument,       NULL, CHAR_MAX+2 },
            { "print-sim",              optional_argument, NULL, CHAR_MAX+3 },
            { "print-options",          no_argument,       NULL, CHAR_MAX+4 },
            { "verbosity-vector",       required_argument, NULL, CHAR_MAX+5 },
            { 0, 0, 0, 0 }
        };

        while ( true )
        {
            c = getopt_long( argC, argV,
                             "E::P:Q:R::S:T:V:W:c:d:e:g:hp:qr:s:t:v::w:",
                             longOptions, &optionIndex );

            if ( c == -1 )
            {
                break;
            }

            switch ( c )
            {
            case 'E':
                if ( optarg )
                {
                    unsigned long long int n;

                    if ( readULLIntBase( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -E and --evo-press must be an\n"
                                 "unsigned integer on form '0b1101', '0xd' "
                                 "'015' or '13', with no space after 'E'.\n"
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->settings->evoPress = n;
                }
                else
                {
                    esi->settings->evoPress |= 1024;  // ??
                }

                break;

            case 'P':
                {
                    unsigned int n;

                    if ( readUInt( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -P and --print-weights-every-"
                                                               "n-rounds\n"
                                 "must be an unsigned integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->settings->printPeriod = n;
                }

                break;

            case 'Q':
                {
                    unsigned int n;

                    if ( readUInt( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -Q and --high-qual must be\n"
                                 "an unsigned integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->evo->highQual = n;
                }

                break;

            case 'R':
                if ( optarg )
                {
                    unsigned int n;

                    if ( readUInt( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -R and --returns must be an\n"
                                 "unsigned integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->settings->returns = n;
                }
                else
                {
                    esi->settings->returns = 1;  // ??
                }

                break;

            case 'S':
                {
                    unsigned long long int n;

                    if ( readULLInt( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -S and --nr-of-signal-types\n"
                                 "must be an unsigned long integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->evo->nrOfSignalTypes = n;
                }

                break;

            case 'T':
                {
                    unsigned long long int n;

                    if ( readULLInt( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -T and --nr-of-signaler-types\n"
                                 "must be an unsigned long integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->evo->nrOfSignalerTypes = n;
                }

                break;

            case 'V':
                {
                    long long int n;

                    if ( readLL( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -V and --resource-value\n"
                                 "must be an integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->evo->resource = n;
                }

                break;

            case 'W':
                {
                    unsigned int n;

                    if ( readUInt( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -W and --weight-presentation\n"
                                 "must be an unsigned integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->settings->weightPresentation = n;
                }

                break;

#if 0
            case 'b':
                {
                    double value;

                    if ( readReal( optarg, &value ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -m and --coop-bound\n"
                                 "must be a real on form '1.2', '3.' or '4'. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->settings->coopBound = value;
                }

                break;
#endif

            case 'c':
                {
                    if ( readCost( optarg, esi->evo ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -c and --cost must\n"
                                 "be integers separated by comma, "
                                 "with no space, \n"
                                 "[signaler-types][signal-types].\n"
                                 "E.g. \"-c 0,20,-10,-5\", where 20 is the\n"
                                 "cost of the first signaler type\n"
                                 "on the second signal type. "
                                 "A last comma is optional.\n"
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }
                }

                break;

            case 'd':
                {
                    long long int n;

                    if ( readLL( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -d and --rec-sig-diff must be\n"
                                 "an integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->evo->recSigDiff = n;
                }

                break;

            case 'e':
                {
                    double value;

                    if ( readReal( optarg, &value ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -e and --change-prob\n"
                                 "must be a real on form '1.2', '3.' or '4'. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->settings->changeProb = value;
                }

                break;

            case 'g':
                {
                    double value;

                    if ( readReal( optarg, &value ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -g and --random-signal-prob\n"
                                 "must be a real on form '1.2', '3.' or '4'. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->settings->randomSignalProb = value;
                }

                break;

            case 'h':
                printHelpMessage(esi);

                return 2;

            case 'p':
                {
                    unsigned int n;

                    if ( readUInt( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -p and --pop must be an\n"
                                 "unsigned integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    if ( n == 0 )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "option -p and --pop must not be 0.\n" );

                        return 1;
                    }

                    esi->evo->pop = n;
                    popIsSet = true;
                }

                break;

            case 'q':
                esi->settings->verbosityVector = 0;

                break;

            case 'r':
                {
                    unsigned long long int n;

                    if ( readULLInt( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -r and --nr-of-rounds must be an\n"
                                 "unsigned long integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->evo->nrOfRounds = n;
                    nrOfRoundsIsSet = true;
                }

                break;

            case 's':
                {
                    unsigned long long int seed;

                    if ( readULLInt( optarg, &seed ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -s and --seed must be an\n"
                                 "unsigned long integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->settings->seed = seed;
                    srand(esi->settings->seed);
                }

                break;

            case 't':
                {
                    unsigned int n;

                    if ( readUInt( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -t and --coop-signal must be\n"
                                 "an unsigned integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->settings->coopSignal = n;
                }

                break;

            case 'v':
                if ( optarg )
                {
                    unsigned int vl;

                    if ( readUInt( optarg, &vl ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -v and --verbose must be an\n"
                                 "unsigned integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    setVerbosityLevel( esi, vl );
                }
                else
                {
                    //esi->settings->verbosityVector = 0xffffffffffffffff;
                    setVerbosityLevel( esi, 8 );
                }

                break;

            case 'w':
                {
                    unsigned int n;

                    if ( readUInt( optarg, &n )  ||  n == 0 )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -w and --start-span\n"
                                 "must be an unsigned integer >= 1. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->settings->startSpan = n;
                }

                break;

            case CHAR_MAX+2:
                printf( "signalSim %s\n", sigSimVersion );

                return 2;

            case CHAR_MAX+3:
                if ( optarg )
                {
                    if ( strcmp( optarg, "no" ) == 0 )
                    {
                        esi->settings->verbosityVector &=
                            ~EvoSimVerbosity_printSim;
                    }
                    else if ( strcmp( optarg, "yes" ) == 0 )
                    {
                        esi->settings->verbosityVector |=
                            EvoSimVerbosity_printSim;
                    }
                    else
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "option --print-sim must be\n"
                                 "no or yes. You supplied %s.\n\n", optarg );

                        return 1;
                    }
                }
                else
                {
                        esi->settings->verbosityVector |=
                            EvoSimVerbosity_printSim;
                }

                break;

            case CHAR_MAX+4:
                printSettings( esi );

                return 2;

            case CHAR_MAX+5:
                {
                    unsigned long long int vv;

                    if ( readULLIntBase( optarg, &vv ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "option --verbosity-vector must be\n"
                                 "an integer on form '0b1101', '0xd' "
                                 "'015' or '13'. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    esi->settings->verbosityVector = vv;
                }

                break;

            default:
                fprintf( stderr, "\nError: getopt returned %d.\n", c );

                return 1;
            }
        }
    }


    // Handle leftover arguments. If no nr-of-rounds has been specified, the
    // first leftover argument is assumed to be that value.
    if ( optind < argC )
    {
        if ( !nrOfRoundsIsSet )
        {
            unsigned long long int n;

            if ( readULLInt( argV[optind], &n ) )
            {
                fprintf( stderr, "\nError: the argument to command line "
                                 "options -r and --nr-of-rounds must be an\n"
                                 "unsigned long integer. "
                                 "You supplied %s.\n\n", argV[optind] );

                return 1;
            }

            esi->evo->nrOfRounds = n;
            nrOfRoundsIsSet = true;

            optind++;
        }

        // Any additional argument is an error.
        if ( optind != argC )
        {
            fprintf( stderr, "\nError: non-option argv elements "
                             "(remember no space between flags, e.g. 'E', "
                             "and optional arguments):\n" );

            for ( ; optind != argC; optind++ )
            {
                fprintf( stderr, "  %s\n", argV[optind]);
            }

            fprintf( stderr, "See signalSim --help.\n\n" );

            return 1;
        }
    }


    // If pop hasn't been set, set it to an appropriate value.
    if ( !popIsSet )
    {
        esi->evo->pop = sigSim_appropriatePop(esi);
    }


    // Add 1 to population size iff pop and recSigDiff aren't both
    // odd or even.
    if ( ( esi->evo->pop & 1 )  !=  ( esi->evo->recSigDiff & 1 ) )
    {
        esi->evo->pop += 1;
    }


    #endif // #ifndef NoGetopt

    return 0;
}



// Returns 0 iff everything went fine and you should continue on.
// Returns 1 iff there was an error. Returns > 1 for e.g. --help and you
// should stop.
int options_parseCommandLineOptions( EvoSimInstance * esi,
                                     int argC, char * * argV )
{
    int result = parseCommandLineOptions( esi, argC, argV );

    #ifndef NoGetopt

    // Reset getopt so that more calls to options_parseCommandLineOptions
    // can be made. An alternative would be to set optind to 1 at the start
    // of parseCommandLineOptions. Best would be though to dump getopt
    // altogether and write something good instead!!
    optind = 1;  // Is this enough???

    #endif // #ifndef NoGetopt

    return result;
}
