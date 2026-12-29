-- fiio-utils - v0.0.1 - Public Domain - https://github.com/dsunshi/fiio-utils

import Data.Bits
import GHC.Word
import Text.Printf
import Data.List hiding (group)

-- Source - https://stackoverflow.com/a/3596536
primes :: [Integer]
primes = sieve [2..]
  where
    sieve (p:xs) = p : sieve [x | x <- xs, x `mod` p > 0]

-- Source - https://stackoverflow.com/a/12876438
group :: Int -> [a] -> [[a]]
group _ [] = []
group n l
  | n > 0 = (take n l) : (group n (drop n l))
  | otherwise = error "Negative or zero n"

-- Table of the LSB of primes less than 1024
table :: [Word8]
table = map lsb $ takeWhile (< 1024) primes
        where
                lsb = (.&.) 0xFF . fromInteger

main :: IO ()
main = putStrLn $ unlines $ map asLine $ group 8 table'
        where
                table'    = map (printf "0x%02X") table :: [String]
                asLine xs = (intercalate ", " xs) ++ ","
